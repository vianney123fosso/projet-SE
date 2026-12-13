#define _GNU_SOURCE /* memfd_create, pipe2, madvise */

#include "obsbus.h"
#include "interrupt.h"
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

/* Tranche d'attente du parent, comme en D31. */
#define SLICE_MS 100

/* sem_timedwait avec un délai relatif. Renvoie 0, ou −1 (errno : ETIMEDOUT, EINTR…). */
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

/* Crée et initialise le segment. Renvoie son descripteur, ou −1. */
static int create_segment(ObsBus *bus, const ObsTopology *topo) {
    /* Sans MFD_CLOEXEC : le descripteur doit passer à travers exec (D34). */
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
    /* Les véhicules n'héritent pas de la projection (D34). */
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
    /* Un atomique à verrou ne marcherait pas entre processus. */
    if (!atomic_is_lock_free(&shared->written) || !atomic_is_lock_free(&shared->end_cause)) {
        fprintf(stderr, "erreur : compteurs atomiques avec verrou sur cette machine\n");
        release(bus);
        close(fd);
        return -1;
    }
    return fd;
}

int bus_launch(ObsBus *bus, const ObsTopology *topo, const char *program, const char *dir) {
    assert(bus != NULL && topo != NULL && program != NULL && dir != NULL);

    bus->pid = 0;
    int fd = create_segment(bus, topo);
    if (fd < 0) {
        return -1;
    }
    /* Tube fermé par un exec réussi : fin de fichier = succès, sinon l'errno de exec (D38). */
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
    if (fflush(NULL) != 0) {   /* sinon les tampons seraient dupliqués dans le fils */
        perror("fflush");
    } else {
        pid = fork();
        if (pid < 0) {
            perror("fork");
        }
    }
    if (pid == 0) {
        /* Ctrl-C va à tout le groupe : seul le parent le traite. SIG_IGN est conservé par exec
           (man 7 signal, « Signal dispositions »). */
        signal(SIGINT, SIG_IGN);
        char *const args[] = {(char *)program, "--fd", fd_text, "--dossier", (char *)dir, NULL};
        execv(program, args);
        int error = errno;
        ssize_t sent = write(control[1], &error, sizeof error);
        _exit(sent == (ssize_t)sizeof error ? 127 : 126);
    }
    close(control[1]);
    close(fd);   /* la projection reste valide ; les véhicules n'hériteront pas de fd */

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

/* D38 : le consommateur est-il terminé ? Si oui, il est récupéré et détaché. */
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
    fprintf(stderr, "affichage terminé : la simulation continue\n");
    return true;
}

void bus_publish(ObsBus *bus, const Observation *obs) {
    assert(bus != NULL && obs != NULL);
    if (bus->pid == 0 || detach_if_finished(bus)) {
        return;
    }

    ObsShared *shared = bus->shared;
    while (wait_ms(&shared->empty, SLICE_MS) != 0) {
        assert(errno == ETIMEDOUT || errno == EINTR);
        /* D36 : en pause, aucune place ne se libérera ; le marqueur de fin n'en a pas besoin. */
        if (interrupt_count > 0 || detach_if_finished(bus)) {
            return;
        }
    }

    int64_t written = atomic_load(&shared->written);
    shared->ring[written % OBS_SLOTS] = *obs;
    shared->end_t = obs->t;
    /* written avant full : un réveil dû à une observation trouve toujours read < written. */
    atomic_store(&shared->written, written + 1);
    if (sem_post(&shared->full) != 0) {
        perror("sem_post");
    }
}

void bus_close(ObsBus *bus, int cause) {
    assert(bus != NULL && cause != OBS_END_NONE);

    if (bus->pid > 0) {
        atomic_store(&bus->shared->end_cause, cause);
        if (sem_post(&bus->shared->full) != 0) {
            perror("sem_post");
        }
        /* P1, option (a) : attendre la fermeture de l'affichage. Le SIGTERM part du
           gestionnaire : un Ctrl-C ne peut pas se perdre entre un test et l'attente.
           WNOWAIT laisse le fils zombie, donc son pid réservé, jusqu'à ce que le gestionnaire
           ne puisse plus l'utiliser (B18). */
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
    /* Taille différente : autre version, ou autre valeur de OBS_SLOTS à la compilation. */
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

int tap_next(ObsTap *tap, Observation *obs, int timeout_ms) {
    assert(tap != NULL && obs != NULL && timeout_ms >= 0);
    ObsShared *shared = tap->shared;

    int r = timeout_ms == 0 ? sem_trywait(&shared->full) : wait_ms(&shared->full, timeout_ms);
    if (r != 0) {
        assert(errno == ETIMEDOUT || errno == EAGAIN || errno == EINTR);
        if (tap_parent_alive(tap)) {
            return TAP_NOTHING;
        }
        /* Le parent a pu publier juste avant de mourir : un mort ne publie plus, donc ce
           dernier essai tranche. */
        if (sem_trywait(&shared->full) != 0) {
            return TAP_ORPHAN;
        }
    }

    int64_t written = atomic_load(&shared->written);
    if (tap->read == written) {
        /* Réveil sans observation à lire : c'est le marqueur (D35). */
        int cause = atomic_load(&shared->end_cause);
        assert(cause != OBS_END_NONE);
        obs_build_end(obs, cause, shared->end_t);
        return TAP_END;
    }

    *obs = shared->ring[tap->read % OBS_SLOTS];
#ifdef VERIFS
    assert(written - tap->read >= 1 && written - tap->read <= OBS_SLOTS);
    assert(tap->read == 0 || obs->t == tap->last_t + 1);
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
