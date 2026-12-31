/* Rôle : une exécution de la campagne S1, S3 à S5 ; mêmes options que sim, métriques sur ]w, T].
 * Décisions : R77, R79, D28 (sim_proc donne le même résultat).
 * Invariants : n'écrit qu'une ligne CSV sur la sortie standard ; ni trace ni observation.
 * Fonctions clés : main.
 */
#include "io/cli.h"
#include "modele/giratoire.h"
#include "modele/sim.h"
#include <stdio.h>
#include <string.h>

/* Vrai si une voie d'anneau est pleine et entièrement à l'arrêt (même critère que DEADLOCK). */
static bool ring_blocked(const State *state) {
    for (int lane = 0; lane < 2 && state->params->giratoire; lane++) {
        int stopped = 0;
        for (int pos = 0; pos < GIR_RING; pos++) {
            int i = state->occ[gir_ring_cell(lane, pos)];
            stopped += i != CELL_FREE && state->vehicles[i].v == 0;
        }
        if (stopped == GIR_RING) {
            return true;
        }
    }
    return false;
}

int main(int argc, char **argv) {
    if (argc == 2 && strcmp(argv[1], "--entete") == 0) {
        puts("densite,vitesse,flux,debit,taux_perte,file,part_arret,part_famine,attente_max,"
             "pas_bloques,episodes_blocage,sans_sortie,debit_pietons,taux_perte_pietons,"
             "attente_pietons");
        return 0;
    }
    Params params;
    Options options;
    cli_parse(argc, argv, &params, &options);
    if (params.steps <= params.warmup) {
        fprintf(stderr, "erreur : il faut -T > -w\n");
        return 1;
    }

    State state;
    state_init(&state, &params);
    state_start(&state);

    long exits = 0, arrivals = 0, lost = 0, passages = 0;
    long ped_arrivals = 0, ped_crossed = 0, ped_lost = 0;
    double present = 0, speed = 0, stopped = 0, famine = 0, queue = 0, ped_queue = 0;
    long max_wait = 0, blocked = 0, episodes = 0, last_exit = params.warmup;
    bool was_blocked = false;
    int n = params_cells(&params);

    while (state.t < params.steps) {
        if (state.t == params.warmup) {
            exits = state.exits;
            arrivals = state.arrivals;
            lost = state.lost;
            passages = state.passages;
            ped_arrivals = state.ped_arrivals;
            ped_crossed = state.ped_crossed;
            ped_lost = state.ped_lost;
        }
        long before = state.exits;
        sim_step(&state);
        if (state.t <= params.warmup) {
            continue;
        }
        if (state.exits > before) {
            last_exit = state.t;
        }
        for (int i = 0; i < n; i++) {
            const Vehicle *car = &state.vehicles[i];
            if (!car->active) {
                continue;
            }
            present++;
            speed += car->v;
            stopped += car->v == 0;
            famine += car->wait_steps >= FAMINE_WAIT_STEPS;
            if (car->wait_steps > max_wait) {
                max_wait = car->wait_steps;
            }
        }
        queue += state_queue_total(&state);
        for (int f = 0; f < PED_FLOWS; f++) {
            ped_queue += state.ped[f].queue;
        }
        bool now = ring_blocked(&state);
        blocked += now;
        episodes += now && !was_blocked;
        was_blocked = now;
    }

    double steps = (double)(params.steps - params.warmup);
    double out = (double)(params.ring ? state.passages - passages : state.exits - exits);
    double in = (double)(state.arrivals - arrivals);
    double ped_in = (double)(state.ped_arrivals - ped_arrivals);
    double crossed = (double)(state.ped_crossed - ped_crossed);
    /* sans_sortie : aucune sortie sur les 1000 derniers pas alors que des véhicules restent. */
    int frozen = !params.ring && state_active_count(&state) > 0 && state.t - last_exit >= 1000;
    /* attente_pietons : loi de Little, file moyenne / débit servi (pas). */
    printf("%.6f,%.6f,%.6f,%.6f,%.6f,%.4f,%.6f,%.6f,%ld,%ld,%ld,%d,%.6f,%.6f,%.4f\n",
           present / (steps * n), present > 0 ? speed / present : 0.0, speed / (steps * n),
           out / steps, in > 0 ? (double)(state.lost - lost) / in : 0.0, queue / steps,
           present > 0 ? stopped / present : 0.0, present > 0 ? famine / present : 0.0, max_wait,
           blocked, episodes, frozen, crossed / steps,
           ped_in > 0 ? (double)(state.ped_lost - ped_lost) / ped_in : 0.0,
           crossed > 0 ? ped_queue / crossed : 0.0);
    state_free(&state);
    return 0;
}
