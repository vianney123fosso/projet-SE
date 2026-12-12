#define _DEFAULT_SOURCE /* MAP_ANONYMOUS ; inclut les interfaces POSIX 2008 */

#include "proc.h"
#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

/* sem_wait relancé s'il est interrompu par un signal : sous Linux, sem_wait n'est jamais
   relancé automatiquement, même avec SA_RESTART (R1). */
static int wait_sem(sem_t *sem) {
    while (sem_wait(sem) != 0) {
        if (errno != EINTR) {
            perror("sem_wait");
            return -1;
        }
    }
    return 0;
}

static int post_sem(sem_t *sem) {
    if (sem_post(sem) != 0) {
        perror("sem_post");
        return -1;
    }
    return 0;
}

/* Processus véhicule de l'emplacement s (§4 de la spec de la phase 3). N'écrit que vnew[s]
   et son emplacement (D26), jamais sur le terminal ni dans les fichiers ; finit par _exit. */
static void vehicle_loop(Shared *shared, int s) {
    State *state = &shared->state;

    for (;;) {
        if (wait_sem(&shared->go[s]) != 0) {
            _exit(2);
        }
        if (shared->finish) {
            _exit(0);
        }
        vehicle_compute(state, s);               /* phase de calcul : lit l'état à t */
        if (post_sem(&shared->done) != 0) {
            _exit(2);
        }
        if (wait_sem(&shared->go[s]) != 0) {
            _exit(2);
        }
        int moved = vehicle_move(state, s);      /* phase de déplacement */
        if (post_sem(&shared->done) != 0) {
            _exit(2);
        }
        if (moved == MOVE_EXITED) {
            _exit(0);
        }
    }
}

/* Crée le processus du véhicule de l'emplacement slot (D23). Renvoie 0, −1 si fork échoue
   (non fatal), −2 pour une erreur fatale. */
static int spawn(Shared *shared, int slot) {
    /* Sans ce fflush, les tampons de stdout et des CSV seraient dupliqués dans le fils. */
    if (fflush(NULL) != 0) {
        perror("fflush");
        return -2;
    }
    pid_t parent = getpid();
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return -1;
    }
    if (pid == 0) {
        /* R18 : si le parent meurt (assertion, kill -9), le noyau envoie SIGKILL au fils, qui
           sinon resterait bloqué sur go[s] pour toujours. Propre à Linux. Si le parent est
           déjà mort avant cet appel, getppid() a changé : le fils s'arrête lui-même. */
        if (prctl(PR_SET_PDEATHSIG, SIGKILL) != 0 || getppid() != parent) {
            _exit(3);
        }
        /* Ctrl-C est envoyé à tout le groupe : seul le parent le traite. Entre le fork et
           cette ligne, le fils a le gestionnaire du parent, qui ne fait que lever un
           indicateur : sans effet (R2). */
        signal(SIGINT, SIG_IGN);
        vehicle_loop(shared, slot);
    }
    shared->pid[slot] = pid;
    shared->alive++;
    return 0;
}

/* Attend la fin du processus de l'emplacement slot. Une fin anormale est une erreur. */
static int reap(Shared *shared, int slot) {
    int status;
    pid_t pid = shared->pid[slot];
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) {
            perror("waitpid");
            return -1;
        }
    }
    shared->alive--;
    shared->pid[slot] = 0;
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        fprintf(stderr, "erreur : processus véhicule %d terminé anormalement\n", (int)pid);
        return -1;
    }
    return 0;
}

Shared *proc_create(const Params *params) {
    assert(params != NULL);

    Shared *shared = mmap(NULL, sizeof *shared, PROT_READ | PROT_WRITE,
                          MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (shared == MAP_FAILED) {
        perror("mmap");
        return NULL;
    }

    shared->params = *params;
    state_attach(&shared->state, &shared->params, shared->vehicles, shared->occ, shared->vnew,
                 shared->order_before, shared->order_after);
    shared->finish = 0;
    shared->alive = 0;
    shared->fork_failures = 0;

    /* pshared = 1 : sémaphores partagés entre processus (D25). */
    for (int s = 0; s < params->road_length; s++) {
        if (sem_init(&shared->go[s], 1, 0) != 0) {
            perror("sem_init");
            munmap(shared, sizeof *shared);
            return NULL;
        }
    }
    if (sem_init(&shared->done, 1, 0) != 0) {
        perror("sem_init");
        munmap(shared, sizeof *shared);
        return NULL;
    }
    return shared;
}

int proc_place(Shared *shared, int x, int v) {
    assert(shared != NULL);
    int slot = state_place(&shared->state, x, v);
    grid_rebuild(&shared->state);
    if (spawn(shared, slot) != 0) {
        return -1;
    }
    return slot;
}

/* Configuration de départ (décisions C et E) : mêmes cases et mêmes id que state_start, un
   processus par véhicule. Renvoie 0, ou −1 si un fork échoue (erreur fatale au départ). */
int proc_start(Shared *shared) {
    assert(shared != NULL);
    int cells[ROAD_LENGTH_MAX];
    int count = initial_positions(&shared->params, cells);
    for (int k = 0; k < count; k++) {
        if (proc_place(shared, cells[k], 0) < 0) {
            return -1;
        }
    }
    return 0;
}

/* Décision B (11/12) : contrôle des véhicules attendus, appelé quand une tranche d'attente
   expire. Une panne se constate par le statut du fils (waitpid), jamais par une durée : un
   fils terminé par un signal, avec un code non nul, ou alors qu'il est encore actif. Un fils
   sorti normalement (code 0, emplacement inactif) est récupéré ici et ne l'est plus à
   l'étape des sorties. Renvoie 0, ou −1 si un véhicule est en panne. */
static int check_vehicles(Shared *shared) {
    for (int s = 0; s < shared->params.road_length; s++) {
        pid_t pid = shared->pid[s];
        if (pid <= 0) {
            continue;
        }
        int status;
        pid_t r = waitpid(pid, &status, WNOHANG);
        while (r < 0 && errno == EINTR) {
            r = waitpid(pid, &status, WNOHANG);
        }
        if (r < 0) {
            perror("waitpid");
            return -1;
        }
        if (r == 0) {
            continue;   /* toujours vivant */
        }
        shared->alive--;
        shared->pid[s] = 0;
        const Vehicle *car = &shared->vehicles[s];
        bool normal = WIFEXITED(status) && WEXITSTATUS(status) == 0 && !car->active;
        if (!normal) {
            if (WIFSIGNALED(status)) {
                fprintf(stderr, "panne : véhicule id %ld (processus %d) tué par le signal %d\n",
                        car->id, (int)pid, WTERMSIG(status));
            } else {
                fprintf(stderr, "panne : véhicule id %ld (processus %d) terminé avec le code %d%s\n",
                        car->id, (int)pid, WIFEXITED(status) ? WEXITSTATUS(status) : -1,
                        car->active ? " alors qu'il était actif" : "");
            }
            return -1;
        }
    }
    return 0;
}

/* Attend un « fini » par tranches de 100 ms. Une tranche expirée n'est pas une panne : elle
   déclenche seulement le contrôle des véhicules. Sur EINTR (Ctrl-C), l'attente reprend : les
   véhicules vivants finissent la phase en cours, et l'indicateur de Ctrl-C est testé entre deux
   pas. Quitter au milieu d'une phase laisserait des véhicules entre leurs deux go[s], et la fin
   normale (finish, puis go[s]) ne les terminerait pas. Un véhicule mort, seul cas où l'attente
   ne finirait pas, est détecté par check_vehicles. */
static int wait_done(Shared *shared) {
    for (;;) {
        struct timespec deadline;
        if (clock_gettime(CLOCK_REALTIME, &deadline) != 0) {
            perror("clock_gettime");
            return -1;
        }
        deadline.tv_nsec += 100L * 1000L * 1000L;
        if (deadline.tv_nsec >= 1000L * 1000L * 1000L) {
            deadline.tv_sec += 1;
            deadline.tv_nsec -= 1000L * 1000L * 1000L;
        }
        if (sem_timedwait(&shared->done, &deadline) == 0) {
            return 0;
        }
        if (errno == ETIMEDOUT) {
            if (check_vehicles(shared) != 0) {
                return -1;
            }
        } else if (errno != EINTR) {
            perror("sem_timedwait");
            return -1;
        }
    }
}

/* Une phase (calcul ou déplacement) : réveiller chaque véhicule actif au début du pas, puis
   attendre autant de « fini » (barrière pilotée par le parent, D25). */
static int run_phase(Shared *shared, const bool *was_active, int count) {
    for (int s = 0; s < shared->params.road_length; s++) {
        if (was_active[s] && post_sem(&shared->go[s]) != 0) {
            return -1;
        }
    }
    for (int k = 0; k < count; k++) {
        if (wait_done(shared) != 0) {
            return -1;
        }
    }
    return 0;
}

int proc_step(Shared *shared) {
    assert(shared != NULL);
    State *state = &shared->state;
    int n = shared->params.road_length;

    bool was_active[ROAD_LENGTH_MAX];
    int x_before[ROAD_LENGTH_MAX];
    int count = 0;
    for (int s = 0; s < n; s++) {
        was_active[s] = state->vehicles[s].active;
        x_before[s] = state->vehicles[s].x;
        count += was_active[s];
    }
    /* V12 : un processus vivant par véhicule actif. */
    assert(shared->alive == count);

    step_begin(state);
    if (run_phase(shared, was_active, count) != 0) {   /* calcul : personne n'écrit la grille */
        return -1;
    }
    if (run_phase(shared, was_active, count) != 0) {   /* déplacement : personne ne lit la grille */
        return -1;
    }

    /* Sorties : le véhicule s'est marqué inactif puis a fini par _exit(0). Passages : sortie,
       ou retour en tête d'anneau, reconnu à une position qui décroît (D29 : v < L). */
    for (int s = 0; s < n; s++) {
        if (!was_active[s]) {
            continue;
        }
        if (!state->vehicles[s].active) {
            /* pid nul : déjà récupéré par check_vehicles pendant l'attente. */
            if (shared->pid[s] > 0 && reap(shared, s) != 0) {
                return -1;
            }
            state->exits++;
            state->passages++;
        } else if (state->vehicles[s].x < x_before[s]) {
            state->passages++;
        }
    }

    int slot = step_end(state);   /* grille, V1–V4, arrivée, entrée, t ← t + 1 */
    if (slot >= 0) {
        int r = spawn(shared, slot);
        if (r == -2) {
            return -1;
        }
        if (r == -1) {
            /* Échec de fork : emplacement remis inactif, le véhicule reste dans la file. */
            entry_cancel(state, slot);
            shared->fork_failures++;
        }
    }
    assert(shared->alive == state_active_count(state));
    return 0;
}

void proc_release(Shared *shared) {
    assert(shared != NULL);
    for (int s = 0; s < shared->params.road_length; s++) {
        sem_destroy(&shared->go[s]);
    }
    sem_destroy(&shared->done);
    if (munmap(shared, sizeof *shared) != 0) {
        perror("munmap");
    }
}

void proc_kill_vehicles(Shared *shared) {
    assert(shared != NULL);

    /* Après une panne, les véhicules peuvent être n'importe où dans le protocole du pas : on
       ne peut pas les terminer par finish. On les tue, puis on les récupère. */
    for (int s = 0; s < shared->params.road_length; s++) {
        if (shared->pid[s] > 0) {
            kill(shared->pid[s], SIGKILL);
        }
    }
    for (int s = 0; s < shared->params.road_length; s++) {
        if (shared->pid[s] > 0) {
            while (waitpid(shared->pid[s], NULL, 0) < 0 && errno == EINTR) {
            }
            shared->pid[s] = 0;
            shared->alive--;
        }
    }
}

int proc_stop_vehicles(Shared *shared) {
    assert(shared != NULL);
    State *state = &shared->state;
    int n = shared->params.road_length;
    int status = 0;

    /* Les véhicules attendent go[s] en tête de boucle : ils y lisent finish et se terminent. */
    shared->finish = 1;
    for (int s = 0; s < n; s++) {
        if (state->vehicles[s].active && shared->pid[s] > 0 && post_sem(&shared->go[s]) != 0) {
            status = -1;
        }
    }
    for (int s = 0; s < n; s++) {
        if (state->vehicles[s].active && shared->pid[s] > 0 && reap(shared, s) != 0) {
            status = -1;
        }
    }
    return status;
}

int proc_check_no_child(void) {
    if (waitpid(-1, NULL, WNOHANG) != -1 || errno != ECHILD) {
        fprintf(stderr, "erreur : il reste des processus fils (V12)\n");
        return -1;
    }
    return 0;
}

int proc_destroy(Shared *shared) {
    int status = proc_stop_vehicles(shared);
    if (proc_check_no_child() != 0) {
        status = -1;
    }
    proc_release(shared);
    return status;
}

void proc_abort(Shared *shared) {
    proc_kill_vehicles(shared);
    proc_release(shared);
}
