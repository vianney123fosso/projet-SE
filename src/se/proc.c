/* Rôle : gestion des processus véhicules, barrière à deux phases et détection de pannes.
 * Décisions : D23 à D26, D28, D30, D31.
 * Invariants : un processus vivant par véhicule actif (V12), pas de deadlock si panne.
 * Fonctions clés : proc_create, proc_start, proc_step, proc_stop_vehicles, proc_destroy.
 */
#define _DEFAULT_SOURCE /* MAP_ANONYMOUS ; inclut les interfaces POSIX 2008 */

#include "se/proc.h"
#include "modele/pietons.h"
#include "obs/cmdbus.h"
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

/* sem_wait relancé s'il est interrompu par un signal (R1). */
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

/* [CODE CRITIQUE SE : Barrière à deux phases par véhicule — D25, D26]
 * Problème : garantir que tous les véhicules lisent l'état à t avant qu'aucun n'écrive sa
 *   nouvelle position, sans course critique entre processus indépendants.
 * Mécanisme : boucle à deux sem_wait(&go[s]) séparés par sem_post(&done) : phase 1
 *   (vehicle_compute, écriture dans vnew[s] uniquement), phase 2 (vehicle_move).
 * Invariant garanti : séparation stricte lecture (t) / écriture (t+1), identité bit-à-bit
 *   avec le moteur séquentiel (D28).
 * Paramètre clé : MAX_VEHICLES (voir include/config.h)
 */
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

/* [CODE CRITIQUE SE : Processus de flux piéton, propositions sans écriture partagée — R61, R65]
 * Problème : 2n processus lisent l'état commun pour décider ; s'ils écrivaient les passages
 *   eux-mêmes, deux flux et les véhicules seraient en course.
 * Mécanisme : après les deux phases des véhicules, le parent poste ped_go[f] ; le flux f
 *   n'écrit que ped_intent[f] puis poste done ; le parent attend les 2n propositions avant de
 *   les valider seul (gir_controls).
 * Invariant garanti : un seul écrivain par donnée ; même résultat que sim (D28).
 * Paramètre clé : PED_FLOWS (voir include/config.h)
 */
static void ped_loop(Shared *shared, int f) {
    for (;;) {
        if (wait_sem(&shared->ped_go[f]) != 0) {
            _exit(2);
        }
        if (shared->finish) {
            _exit(0);
        }
        ped_compute(&shared->state, f);
        if (post_sem(&shared->done) != 0) {
            _exit(2);
        }
    }
}

/* [CODE CRITIQUE SE : Création d'un processus véhicule et garde-fou parent mort — D23, R18]
 * Problème : créer un processus dédié par véhicule sans dupliquer les tampons stdio ni laisser
 *   de processus orphelin bloqué si le parent meurt brutalement.
 * Mécanisme : fflush(NULL) avant fork(), prctl(PR_SET_PDEATHSIG, SIGKILL) + contrôle
 *   getppid() != parent dans le fils, SIGINT ignoré (géré par le parent seul).
 * Invariant garanti : aucun orphelin survivant à la mort du parent ; un échec de fork()
 *   est remonté (-1) sans corrompre la simulation.
 * Paramètre clé : MAX_VEHICLES (voir include/config.h)
 */
static pid_t fork_child(void) {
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
        if (prctl(PR_SET_PDEATHSIG, SIGKILL) != 0 || getppid() != parent) {
            _exit(3);
        }
        signal(SIGINT, SIG_IGN);
        cmd_close_in_vehicle();   /* R65 : le tube de commande est au parent seul */
    }
    return pid;
}

/* 0, -1 si fork échoue, -2 sur une autre erreur. */
static int spawn(Shared *shared, int slot) {
    pid_t pid = fork_child();
    if (pid < 0) {
        return (int)pid;
    }
    if (pid == 0) {
        vehicle_loop(shared, slot);
    }
    shared->pid[slot] = pid;
    shared->alive++;
    return 0;
}

/* Les processus de flux naissent au premier pas, après le lancement de l'affichage (D33). */
static int spawn_peds(Shared *shared) {
    for (int f = 0; f < PED_FLOWS; f++) {
        if (shared->ped_pid[f] > 0) {
            continue;
        }
        pid_t pid = fork_child();
        if (pid < 0) {
            return -1;
        }
        if (pid == 0) {
            ped_loop(shared, f);
        }
        shared->ped_pid[f] = pid;
    }
    return 0;
}

/* Attend les processus de flux (tués d'abord si kill_first). */
static int stop_peds(Shared *shared, bool kill_first) {
    int status = 0;
    for (int f = 0; f < PED_FLOWS; f++) {
        pid_t pid = shared->ped_pid[f];
        if (pid <= 0) {
            continue;
        }
        if (kill_first) {
            kill(pid, SIGKILL);
        } else if (post_sem(&shared->ped_go[f]) != 0) {
            status = -1;
        }
        int code;
        pid_t r;
        do {
            r = waitpid(pid, &code, 0);
        } while (r < 0 && errno == EINTR);
        if (!kill_first && (r < 0 || !WIFEXITED(code) || WEXITSTATUS(code) != 0)) {
            fprintf(stderr, "erreur : processus piéton %d terminé anormalement\n", (int)pid);
            status = -1;
        }
        shared->ped_pid[f] = 0;
    }
    return status;
}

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

/* [CODE CRITIQUE SE : Segment partagé anonyme et sémaphores inter-processus — D24, D25]
 * Problème : partager l'état du modèle et les sémaphores de barrière entre le parent et tous
 *   les processus véhicules créés par fork().
 * Mécanisme : mmap(MAP_SHARED | MAP_ANONYMOUS) puis sem_init(..., pshared = 1, 0) pour
 *   go[0..voies*L-1] et done.
 * Invariant garanti : même espace d'état que le mode séquentiel, visibilité immédiate entre
 *   parent et fils après barrière.
 * Paramètre clé : MAX_VEHICLES, MAX_CELLS (voir include/config.h)
 */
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

    for (int s = 0; s < params_cells(params); s++) {
        if (sem_init(&shared->go[s], 1, 0) != 0) {
            perror("sem_init");
            munmap(shared, sizeof *shared);
            return NULL;
        }
    }
    for (int f = 0; f < PED_FLOWS; f++) {
        shared->ped_pid[f] = 0;
        if (sem_init(&shared->ped_go[f], 1, 0) != 0) {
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

int proc_start(Shared *shared) {
    assert(shared != NULL);
    int cells[MAX_CELLS];
    int count = initial_positions(&shared->params, cells);
    for (int k = 0; k < count; k++) {
        if (proc_place(shared, cells[k], 0) < 0) {
            return -1;
        }
    }
    return 0;
}

/* Contrôle des processus attendus après expiration d'une tranche (D31). */
static int check_vehicles(Shared *shared) {
    for (int f = 0; f < PED_FLOWS; f++) {
        if (shared->ped_pid[f] > 0 && waitpid(shared->ped_pid[f], NULL, WNOHANG) > 0) {
            fprintf(stderr, "panne : processus piéton %d terminé\n", (int)shared->ped_pid[f]);
            shared->ped_pid[f] = 0;
            return -1;
        }
    }
    for (int s = 0; s < params_cells(&shared->params); s++) {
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
            continue;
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

/* [CODE CRITIQUE SE : Détection de panne véhicule par tranche temporisée — D31]
 * Problème : un véhicule tué ou planté ne poste jamais done, ce qui bloquerait indéfiniment
 *   sem_wait(&done) dans le parent.
 * Mécanisme : sem_timedwait par tranches de WAIT_SLICE_MS ms ; sur ETIMEDOUT, sondage
 *   non bloquant waitpid(WNOHANG) de chaque véhicule vivant (check_vehicles). Sur EINTR,
 *   reprise pour finir proprement la phase en cours avant de traiter SIGINT.
 * Invariant garanti : aucune fausse détection sur ralentissement, détection bornée à
 *   WAIT_SLICE_MS ms lors d'une panne réelle.
 * Paramètre clé : WAIT_SLICE_MS (voir include/config.h)
 */
static int wait_done(Shared *shared) {
    for (;;) {
        struct timespec deadline;
        if (clock_gettime(CLOCK_REALTIME, &deadline) != 0) {
            perror("clock_gettime");
            return -1;
        }
        deadline.tv_sec += WAIT_SLICE_MS / 1000;
        deadline.tv_nsec += (long)(WAIT_SLICE_MS % 1000) * 1000000L;
        if (deadline.tv_nsec >= 1000000000L) {
            deadline.tv_sec += 1;
            deadline.tv_nsec -= 1000000000L;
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

static int ped_round(Shared *shared) {
    for (int f = 0; f < PED_FLOWS; f++) {
        if (post_sem(&shared->ped_go[f]) != 0) {
            return -1;
        }
    }
    for (int f = 0; f < PED_FLOWS; f++) {
        if (wait_done(shared) != 0) {
            return -1;
        }
    }
    gir_controls(&shared->state);
    return 0;
}

static int run_phase(Shared *shared, const bool *was_active, int count) {
    for (int s = 0; s < params_cells(&shared->params); s++) {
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
    int n = params_cells(&shared->params);

    bool was_active[MAX_VEHICLES];
    int x_before[MAX_VEHICLES];
    int count = 0;
    for (int s = 0; s < n; s++) {
        was_active[s] = state->vehicles[s].active;
        x_before[s] = state->vehicles[s].x;
        count += was_active[s];
    }
    assert(shared->alive == count);

    if (shared->params.giratoire && spawn_peds(shared) != 0) {
        return -1;
    }

    step_begin(state);
    if (run_phase(shared, was_active, count) != 0) {
        return -1;
    }
    /* Entre les deux barrières, tous les véhicules attendent : le parent arbitre seul. */
    step_arbitrate(state);
    if (run_phase(shared, was_active, count) != 0) {
        return -1;
    }

    for (int s = 0; s < n; s++) {
        if (!was_active[s]) {
            continue;
        }
        if (!state->vehicles[s].active) {
            if (shared->pid[s] > 0 && reap(shared, s) != 0) {
                return -1;
            }
            state->exits++;
            state->passages++;
            const Vehicle *car = &state->vehicles[s];
            if (car->cls == VEH_CLASS_AMBULANCE) {
                state->amb_exits++;
                state->amb_time_sum += state->t + 1 - car->enter_t;
            }
        } else if (shared->params.ring && state->vehicles[s].x % shared->params.road_length <
                                              x_before[s] % shared->params.road_length) {
            /* Position, et non cellule : un changement de voie n'est pas un passage. */
            state->passages++;
        }
    }

    step_end(state);
    for (int k = 0; k < state->entered_count; k++) {
        int r = spawn(shared, state->entered[k]);
        if (r == -2) {
            return -1;
        }
        if (r == -1) {
            /* Annulation de la dernière entrée à la première sans processus. */
            for (int m = state->entered_count - 1; m >= k; m--) {
                entry_cancel(state, state->entered[m]);
                shared->fork_failures++;
            }
            break;
        }
    }
    assert(shared->alive == state_active_count(state));
    return shared->params.giratoire ? ped_round(shared) : 0;
}

void proc_release(Shared *shared) {
    assert(shared != NULL);
    for (int s = 0; s < params_cells(&shared->params); s++) {
        sem_destroy(&shared->go[s]);
    }
    for (int f = 0; f < PED_FLOWS; f++) {
        sem_destroy(&shared->ped_go[f]);
    }
    sem_destroy(&shared->done);
    if (munmap(shared, sizeof *shared) != 0) {
        perror("munmap");
    }
}

void proc_kill_vehicles(Shared *shared) {
    assert(shared != NULL);
    stop_peds(shared, true);

    for (int s = 0; s < params_cells(&shared->params); s++) {
        if (shared->pid[s] > 0) {
            kill(shared->pid[s], SIGKILL);
        }
    }
    for (int s = 0; s < params_cells(&shared->params); s++) {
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
    int n = params_cells(&shared->params);
    int status = 0;

    shared->finish = 1;
    status = stop_peds(shared, false);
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

/* [CODE CRITIQUE SE : Réinitialisation sans zombie ni sémaphore résiduel — tâche 12]
 * Problème : repartir de t = 0 en cours d'exécution alors qu'un processus par véhicule et par
 *   flux piéton attend son sémaphore ; en oublier un laisserait un zombie ou un jeton en trop.
 * Mécanisme : le parent seul, entre deux pas : finish = 1, un sem_post par fils, waitpid de
 *   chacun ; puis état réinitialisé dans le même segment, finish = 0 et nouveaux fork. Le
 *   consommateur et les tubes restent ouverts.
 * Invariant garanti : alive == 0 avant la réinitialisation ; tous les sémaphores valent 0 (chaque
 *   jeton posté a été pris par un fils terminé) ; la suite est celle d'un lancement neuf (D28).
 * Paramètre clé : MAX_VEHICLES, PED_FLOWS (voir include/config.h)
 */
int proc_reset(Shared *shared) {
    assert(shared != NULL);
    if (proc_stop_vehicles(shared) != 0) {
        return -1;
    }
    assert(shared->alive == 0);
    shared->finish = 0;
    state_attach(&shared->state, &shared->params, shared->vehicles, shared->occ, shared->vnew,
                 shared->order_before, shared->order_after);
    return proc_start(shared);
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
