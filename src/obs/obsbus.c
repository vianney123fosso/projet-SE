/* Rôle : tampon circulaire partagé producteur/consommateur (-g) via memfd_create.
 * Décisions : D34, D36, D38, B18.
 * Invariants : MADV_DONTFORK (véhicules isolés), written mis à jour avant sem_post(full).
 * Fonctions clés : bus_launch, bus_publish, bus_close, tap_attach, tap_next, tap_detach.
 */
#define _GNU_SOURCE /* memfd_create, pipe2, madvise */

#include "obs/obsbus.h"
#include "se/interrupt.h"
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static int wait_ms(sem_t *sem, int timeout_ms) {
    struct timespec deadline;
    if (clock_gettime(CLOCK_REALTIME, &deadline) != 0) {
        return -1;
    }
    deadline.tv_sec += timeout_ms / 1000;
    deadline.tv_nsec += (timeout_ms % 1000) * 1000000L;
    if (deadline.tv_nsec >= 1000000000L) {
        deadline.tv_sec += 1;
        deadline.tv_nsec -= 1000000000L;
    }
    return sem_timedwait(sem, &deadline);
}

/* ---------- Producteur ---------- */

static void release(ObsBus *bus) {
    sem_destroy(&bus->shared->empty);
    sem_destroy(&bus->shared->full);
    if (munmap(bus->shared, sizeof *bus->shared) != 0) {
        perror("munmap");
    }
    bus->shared = NULL;
}

/* [CODE CRITIQUE SE : Segment d'observation anonyme et isolation des véhicules — D34]
 * Problème : partager un tampon circulaire avec un programme externe lancé par exec(), tout
 *   en interdisant l'accès aux processus véhicules créés ensuite par fork().
 * Mécanisme : memfd_create() sans MFD_CLOEXEC (passe à travers exec), madvise(MADV_DONTFORK)
 *   pour exclure les véhicules, et vérification atomic_is_lock_free() inter-processus.
 * Invariant garanti : les véhicules n'ont ni le fd ni la projection ; aucun verrou caché
 *   sur les compteurs atomiques.
 * Paramètre clé : OBS_SLOTS (voir include/config.h)
 */
static int create_segment(ObsBus *bus, const ObsTopology *topo) {
    int fd = memfd_create("observations", 0);
    if (fd < 0) {
        perror("memfd_create");
        return -1;
    }
    if (ftruncate(fd, sizeof(ObsShared)) != 0) {
        perror("ftruncate");
        close(fd);
        return -1;
    }
    ObsShared *shared = mmap(NULL, sizeof *shared, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (shared == MAP_FAILED) {
        perror("mmap");
        close(fd);
        return -1;
    }
    bus->shared = shared;
    if (madvise(shared, sizeof *shared, MADV_DONTFORK) != 0) {
        perror("madvise");
        munmap(shared, sizeof *shared);
        close(fd);
        return -1;
    }

    shared->topo = *topo;
    shared->parent_pid = getpid();
    atomic_init(&shared->written, 0);
    atomic_init(&shared->end_cause, OBS_END_NONE);
    shared->end_t = -1;
    if (sem_init(&shared->empty, 1, OBS_SLOTS) != 0 || sem_init(&shared->full, 1, 0) != 0) {
        perror("sem_init");
        munmap(shared, sizeof *shared);
        close(fd);
        return -1;
    }
    if (!atomic_is_lock_free(&shared->written) || !atomic_is_lock_free(&shared->end_cause)) {
        fprintf(stderr, "erreur : compteurs atomiques avec verrou sur cette machine\n");
        release(bus);
        close(fd);
        return -1;
    }
    return fd;
}

/* [CODE CRITIQUE SE : Lancement du consommateur et remontée d'erreur exec via tube — D34, D38]
 * Problème : détecter de manière fiable si execv() du consommateur échoue (programme absent
 *   ou non exécutable) sans confondre avec un démarrage réussi.
 * Mécanisme : tube pipe2(..., O_CLOEXEC) ; si execv() réussit, le tube se ferme (read == 0),
 *   sinon le fils écrit errno avant _exit(). Le consommateur ignore SIGINT.
 * Invariant garanti : échec d'exec remonté au parent avec son errno exact ; fd fermé côté
 *   parent avant tout fork() véhicule.
 * Paramètre clé : OBS_SLOTS (voir include/config.h)
 */
int bus_launch(ObsBus *bus, const ObsTopology *topo, const char *program, const char *dir,
               int cmd_fd) {
    assert(bus != NULL && topo != NULL && program != NULL && dir != NULL);

    bus->pid = 0;
    bus->stop_on_close = false;
    int fd = create_segment(bus, topo);
    if (fd < 0) {
        return -1;
    }
    int control[2];
    if (pipe2(control, O_CLOEXEC) != 0) {
        perror("pipe2");
        release(bus);
        close(fd);
        return -1;
    }
    char fd_text[16];
    snprintf(fd_text, sizeof fd_text, "%d", fd);

    pid_t pid = -1;
    if (fflush(NULL) != 0) {
        perror("fflush");
    } else {
        pid = fork();
        if (pid < 0) {
            perror("fork");
        }
    }
    if (pid == 0) {
        signal(SIGINT, SIG_IGN);
        char cmd_text[16];
        char *args[] = {(char *)program, "--fd", fd_text, "--dossier", (char *)dir, NULL, NULL, NULL};
        if (cmd_fd >= 0) {
            /* Seul descripteur du tube qui traverse exec : l'écriture, pour l'affichage. */
            snprintf(cmd_text, sizeof cmd_text, "%d", cmd_fd);
            args[5] = "--cmd-fd";
            args[6] = cmd_text;
            if (fcntl(cmd_fd, F_SETFD, 0) != 0) {
                _exit(126);
            }
        }
        execv(program, args);
        int error = errno;
        ssize_t sent = write(control[1], &error, sizeof error);
        _exit(sent == (ssize_t)sizeof error ? 127 : 126);
    }
    close(control[1]);
    close(fd);

    int error = 0;
    ssize_t size = 0;
    if (pid > 0) {
        do {
            size = read(control[0], &error, sizeof error);
        } while (size < 0 && errno == EINTR);
    }
    close(control[0]);
    if (pid < 0 || size != 0) {
        if (pid > 0) {
            fprintf(stderr, "erreur : impossible de lancer %s : %s\n", program, strerror(error));
            while (waitpid(pid, NULL, 0) < 0 && errno == EINTR) {
            }
        }
        release(bus);
        return -1;
    }
    bus->pid = pid;
    return 0;
}

static bool detach_if_finished(ObsBus *bus) {
    pid_t r;
    do {
        r = waitpid(bus->pid, NULL, WNOHANG);
    } while (r < 0 && errno == EINTR);
    if (r == 0) {
        return false;
    }
    if (r < 0) {
        perror("waitpid");
    }
    bus->pid = 0;
    fprintf(stderr, "affichage terminé : %s\n",
            bus->stop_on_close ? "arrêt (-T 0)" : "la simulation continue");
    return true;
}

bool bus_alive(ObsBus *bus) {
    return bus->pid != 0 && !detach_if_finished(bus);
}

int bus_lead(const ObsBus *bus) {
    int empty = 0;
    if (sem_getvalue(&bus->shared->empty, &empty) != 0) {
        perror("sem_getvalue");
    }
    return OBS_SLOTS - empty;
}

/* [CODE CRITIQUE SE : Publication bornée producteur-consommateur — D36, D38]
 * Problème : borner l'avance de la simulation à OBS_SLOTS observations sans bloquer
 *   indéfiniment si l'affichage est en pause, fermé ou interrompu par Ctrl-C.
 * Mécanisme : sem_timedwait(&empty, WAIT_SLICE_MS) avec contrôle interrupt_count et
 *   waitpid(WNOHANG) ; copie dans ring[written % OBS_SLOTS], puis atomic_store(&written)
 *   strictement avant sem_post(&full).
 * Invariant garanti : tout réveil sur full dû à une observation voit read < written ;
 *   la fermeture du consommateur détache le bus sans bloquer la simulation.
 * Paramètre clé : OBS_SLOTS, WAIT_SLICE_MS (voir include/config.h)
 */
void bus_publish(ObsBus *bus, const Observation *obs) {
    assert(bus != NULL && obs != NULL);
    if (bus->pid == 0 || detach_if_finished(bus)) {
        return;
    }

    ObsShared *shared = bus->shared;
    while (wait_ms(&shared->empty, WAIT_SLICE_MS) != 0) {
        assert(errno == ETIMEDOUT || errno == EINTR);
        if (interrupt_count > 0 || detach_if_finished(bus)) {
            return;
        }
    }

    int64_t written = atomic_load(&shared->written);
    shared->ring[written % OBS_SLOTS] = *obs;
    shared->end_t = obs->t;
    atomic_store(&shared->written, written + 1);
    if (sem_post(&shared->full) != 0) {
        perror("sem_post");
    }
}

/* [CODE CRITIQUE SE : Fermeture synchronisée du bus et attente sans réutilisation de PID — D38, B18]
 * Problème : signaler la fin au consommateur puis attendre sa fermeture tout en permettant
 *   au gestionnaire SIGINT d'envoyer SIGTERM sans risque de race sur le PID.
 * Mécanisme : écriture de end_cause, sem_post(full), pose de interrupt_term_pid, attente
 *   par waitid(WEXITED | WNOWAIT) qui conserve le zombie, remise à 0 de interrupt_term_pid,
 *   puis waitpid() final.
 * Invariant garanti : le PID n'est jamais réutilisé tant que le gestionnaire SIGINT peut
 *   l'utiliser ; aucun consommateur zombie ne subsiste.
 * Paramètre clé : WAIT_SLICE_MS (voir include/config.h)
 */
void bus_close(ObsBus *bus, int cause) {
    assert(bus != NULL && cause != OBS_END_NONE);

    if (bus->pid > 0) {
        atomic_store(&bus->shared->end_cause, cause);
        if (sem_post(&bus->shared->full) != 0) {
            perror("sem_post");
        }
        interrupt_term_pid = bus->pid;
        siginfo_t info;
        while (waitid(P_PID, (id_t)bus->pid, &info, WEXITED | WNOWAIT) != 0) {
            if (errno != EINTR) {
                perror("waitid");
                break;
            }
        }
        interrupt_term_pid = 0;
        while (waitpid(bus->pid, NULL, 0) < 0) {
            if (errno != EINTR) {
                perror("waitpid");
                break;
            }
        }
        bus->pid = 0;
    }
    release(bus);
}

/* ---------- Consommateur ---------- */

int tap_attach(ObsTap *tap, int fd) {
    assert(tap != NULL);

    struct stat info;
    if (fstat(fd, &info) != 0) {
        perror("descripteur du segment");
        return -1;
    }
    if (info.st_size != (off_t)sizeof(ObsShared)) {
        fprintf(stderr, "erreur : segment de %lld octets, attendu %zu\n", (long long)info.st_size,
                sizeof(ObsShared));
        return -1;
    }
    ObsShared *shared = mmap(NULL, sizeof *shared, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (shared == MAP_FAILED) {
        perror("mmap");
        return -1;
    }
    close(fd);
    if (shared->topo.magic != OBS_MAGIC || shared->topo.version != OBS_VERSION) {
        fprintf(stderr, "erreur : segment d'un format inconnu\n");
        munmap(shared, sizeof *shared);
        return -1;
    }
    tap->shared = shared;
    tap->read = 0;
    tap->last_t = -1;
    return 0;
}

bool tap_parent_alive(const ObsTap *tap) {
    return getppid() == tap->shared->parent_pid;
}

/* [CODE CRITIQUE SE : Consommation d'observations et détection de parent mort — D34, D38]
 * Problème : lire les observations publiées et distinguer le marqueur de fin normal d'une
 *   disparition brutale du parent, sans perdre la dernière observation publiée.
 * Mécanisme : attente sur full ; si délai expiré et getppid() != parent_pid, dernier
 *   sem_trywait(&full) avant de conclure TAP_ORPHAN ; comparaison read == written pour
 *   identifier le marqueur de fin.
 * Invariant garanti : aucune observation publiée avant la mort du parent n'est perdue ;
 *   le marqueur de fin ne consomme pas d'emplacement dans ring.
 * Paramètre clé : OBS_SLOTS (voir include/config.h)
 */
int tap_next(ObsTap *tap, Observation *obs, int timeout_ms) {
    assert(tap != NULL && obs != NULL && timeout_ms >= 0);
    ObsShared *shared = tap->shared;

    int r = timeout_ms == 0 ? sem_trywait(&shared->full) : wait_ms(&shared->full, timeout_ms);
    if (r != 0) {
        assert(errno == ETIMEDOUT || errno == EAGAIN || errno == EINTR);
        if (tap_parent_alive(tap)) {
            return TAP_NOTHING;
        }
        if (sem_trywait(&shared->full) != 0) {
            return TAP_ORPHAN;
        }
    }

    int64_t written = atomic_load(&shared->written);
    if (tap->read == written) {
        int cause = atomic_load(&shared->end_cause);
        assert(cause != OBS_END_NONE);
        obs_build_end(obs, cause, shared->end_t);
        return TAP_END;
    }

    *obs = shared->ring[tap->read % OBS_SLOTS];
#ifdef VERIFS
    assert(written - tap->read >= 1 && written - tap->read <= OBS_SLOTS);
    assert(tap->read == 0 || obs->t == tap->last_t + 1 || obs->t == 0);
#endif
    tap->read++;
    tap->last_t = obs->t;
    if (sem_post(&shared->empty) != 0) {
        perror("sem_post");
    }
    return TAP_OBSERVATION;
}

void tap_detach(ObsTap *tap) {
    assert(tap != NULL);
    if (munmap(tap->shared, sizeof *tap->shared) != 0) {
        perror("munmap");
    }
    tap->shared = NULL;
}
