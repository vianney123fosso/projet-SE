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
        bool exited = vehicle_move(state, s);    /* phase de déplacement */
        if (post_sem(&shared->done) != 0) {
            _exit(2);
        }
        if (exited) {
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

/* Une phase (calcul ou déplacement) : réveiller chaque véhicule actif au début du pas, puis
   attendre autant de « fini » (barrière pilotée par le parent, D25). */
static int run_phase(Shared *shared, const bool *was_active, int count) {
    for (int s = 0; s < shared->params.road_length; s++) {
        if (was_active[s] && post_sem(&shared->go[s]) != 0) {
            return -1;
        }
    }
    for (int k = 0; k < count; k++) {
        if (wait_sem(&shared->done) != 0) {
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
    int count = 0;
    for (int s = 0; s < n; s++) {
        was_active[s] = state->vehicles[s].active;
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

    /* Sorties : le véhicule s'est marqué inactif puis a fini par _exit(0). */
    for (int s = 0; s < n; s++) {
        if (was_active[s] && !state->vehicles[s].active) {
            if (reap(shared, s) != 0) {
                return -1;
            }
            state->exits++;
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

int proc_destroy(Shared *shared) {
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

    /* V12 en fin d'exécution : plus aucun fils à attendre. */
    if (waitpid(-1, NULL, WNOHANG) != -1 || errno != ECHILD) {
        fprintf(stderr, "erreur : il reste des processus fils (V12)\n");
        status = -1;
    }

    for (int s = 0; s < n; s++) {
        sem_destroy(&shared->go[s]);
    }
    sem_destroy(&shared->done);
    if (munmap(shared, sizeof *shared) != 0) {
        perror("munmap");
        status = -1;
    }
    return status;
}
