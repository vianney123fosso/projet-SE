/* Rôle : temps de parcours de l'ambulance sur la route à deux voies (tâche 7, étape 6).
 * Décisions : R64 (injection), R77 (500 + 5000 pas, 30 graines).
 * Invariants : gamma = 0, une seule ambulance à la fois, mêmes graines entre scénarios.
 * Fonctions clés : run, main.
 */
#include "modele/sim.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* Valeurs provisoires (R77 ne fixe ni la longueur de la route droite ni les densités). */
#define ROAD_LENGTH_MEASURE 100
#define INJECTION_SPACING 20   /* pas entre la sortie d'une ambulance et l'injection suivante */

typedef struct {
    long trips;        /* ambulances sorties */
    double travel;     /* somme des pas entre entrée et sortie */
    double wait;       /* somme des pas entre injection et entrée */
} Result;

static void run(const Params *base, Result *result) {
    Params params = *base;
    State state;
    state_init(&state, &params);
    params.inject_t = MEASURE_WARMUP_STEPS + 1;
    long entered_at = -1, id = 0;

    while (state.t < MEASURE_WARMUP_STEPS + MEASURE_STEPS) {
        sim_step(&state);
        if (id == 0) {
            for (int k = 0; k < state.entered_count; k++) {
                const Vehicle *car = &state.vehicles[state.entered[k]];
                if (car->cls == VEH_CLASS_AMBULANCE) {
                    id = car->id;
                    entered_at = state.t;
                    result->wait += (double)(state.t - params.inject_t);
                }
            }
            continue;
        }
        bool present = false;
        for (int i = 0; i < params_cells(&params) && !present; i++) {
            present = state.vehicles[i].active && state.vehicles[i].id == id;
        }
        if (!present) {
            result->trips++;
            result->travel += (double)(state.t - entered_at);
            id = 0;
            params.inject_t = state.t + INJECTION_SPACING;
        }
    }
    state_free(&state);
}

/* usage : mesure_ambulance [graines] ; l'écart-type porte sur les moyennes par graine. */
int main(int argc, char **argv) {
    int seeds = argc > 1 ? atoi(argv[1]) : MEASURE_SEEDS;
    if (seeds < 2) {
        fprintf(stderr, "usage : %s [graines >= 2]\n", argv[0]);
        return 1;
    }
    static const double alphas[] = {0.0, 0.1, 0.3, 0.5, 0.7, 0.9};
    static const double brakes[] = {0.0, 0.2, 0.5};
    static const char *const names[] = {"vide", "sans_priorite", "avec_priorite"};

    printf("# L=%d v_max=%d chauffe=%d mesure=%d graines=%d (L et alpha provisoires)\n",
           ROAD_LENGTH_MEASURE, V_MAX_DEFAULT, MEASURE_WARMUP_STEPS, MEASURE_STEPS, seeds);
    printf("scenario,alpha,p,trajets,parcours_moyen,attente_entree_moyenne,graines,parcours_moyenne_graines,parcours_ecart_type\n");
    for (size_t b = 0; b < sizeof brakes / sizeof brakes[0]; b++) {
        for (size_t a = 0; a < sizeof alphas / sizeof alphas[0]; a++) {
            /* alpha = 0 : route vide ; sinon sans puis avec priorité. */
            for (int s = alphas[a] == 0.0 ? 0 : 1; s <= (alphas[a] == 0.0 ? 0 : 2); s++) {
                Params params;
                params_default(&params);
                params.lanes = 2;
                params.road_length = ROAD_LENGTH_MEASURE;
                params.alpha = alphas[a];
                params.p = brakes[b];
                params.priority = s != 1;
                Result r = {0, 0.0, 0.0};
                double sum = 0.0, squares = 0.0;
                int used = 0;
                for (int seed = 1; seed <= seeds; seed++) {
                    params.seed = (uint64_t)seed;
                    Result one = {0, 0.0, 0.0};
                    run(&params, &one);
                    r.trips += one.trips;
                    r.travel += one.travel;
                    r.wait += one.wait;
                    if (one.trips > 0) {
                        double mean = one.travel / (double)one.trips;
                        sum += mean;
                        squares += mean * mean;
                        used++;
                    }
                }
                double mean = used > 0 ? sum / used : 0.0;
                double var = used > 1 ? (squares - used * mean * mean) / (used - 1) : 0.0;
                double n = r.trips > 0 ? (double)r.trips : 1.0;
                printf("%s,%.2f,%.2f,%ld,%.3f,%.3f,%d,%.3f,%.3f\n", names[s], alphas[a], brakes[b],
                       r.trips, r.travel / n, r.wait / n, used, mean,
                       var > 0.0 ? sqrt(var) : 0.0);
            }
        }
    }
    return 0;
}
