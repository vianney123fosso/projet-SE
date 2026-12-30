#include "check.h"
#include "io/render.h"
#include "modele/sim.h"
#include <string.h>

/* Anneau (D29) et configurations de départ (décisions C et E du 11/12). Les traces attendues
   sont calculées à la main dans les commentaires. */

static void run_expected(const char *name, State *state, const char *const *expected, int n,
                         const long *passages) {
    char road[ROAD_LENGTH_MAX + 1];
    for (int t = 0; t < n; t++) {
        render_road(state, road);
        CHECK(strcmp(road, expected[t]) == 0, "%s, t=%d : %s, attendu %s", name, t, road, expected[t]);
        CHECK(state->passages == passages[t], "%s, t=%d : %ld passages, attendu %ld", name, t,
              state->passages, passages[t]);
        if (t + 1 < n) {
            sim_step(state);
        }
    }
}

int main(void) {
    Params params;
    State state;

    /* A. Un véhicule seul, L = 5, v_max = 9, p = 0, départ x = 2. Vitesses 1, 2, 3, 4, 4 :
       l'écart d'un véhicule seul est plafonné à L − 1 = 4 (sa propre case). Positions
       3, 5 → 0 (passage), 3, 7 → 2 (passage), 6 → 1 (passage). */
    params_default(&params);
    params.road_length = 5;
    params.v_max = 9;
    params.ring = true;
    params.alpha = 0.0;
    params.steps = 5;
    state_init(&state, &params);
    state_place(&state, 2, 0);
    grid_rebuild(&state);
    const char *const a[] = {"..0..", "...1.", "2....", "...3.", "..4..", ".4..."};
    const long a_pass[] = {0, 0, 1, 1, 2, 3};
    run_expected("A, véhicule seul", &state, a, 6, a_pass);
    state_free(&state);

    /* B. Deux véhicules, L = 6, x = 0 et 3, v_max = 5, p = 0. Écart 2 pour chacun à chaque
       pas : vitesses 1 puis 2, régime à 2 cases par pas ; passages aux pas 2 (4 → 0) et
       4 (5 → 1). */
    params_default(&params);
    params.road_length = 6;
    params.ring = true;
    params.alpha = 0.0;
    params.steps = 4;
    state_init(&state, &params);
    state_place(&state, 3, 0);
    state_place(&state, 0, 0);
    grid_rebuild(&state);
    const char *const b[] = {"0..0..", ".1..1.", "2..2..", "..2..2", ".2..2."};
    const long b_pass[] = {0, 0, 1, 1, 2};
    run_expected("B, deux véhicules", &state, b, 5, b_pass);
    state_free(&state);

    /* C. Anneau plein : aucun écart, personne ne bouge, aucun passage. */
    params_default(&params);
    params.road_length = 6;
    params.ring = true;
    params.alpha = 0.0;
    params.start = START_FULL;
    params.steps = 10;
    params.p = 0.5;
    state_init(&state, &params);
    state_start(&state);
    for (int t = 0; t < 10; t++) {
        sim_step(&state);
    }
    char road[ROAD_LENGTH_MAX + 1];
    render_road(&state, road);
    CHECK(strcmp(road, "000000") == 0 && state.passages == 0, "C, anneau plein : %s, %ld passages",
          road, state.passages);
    state_free(&state);

    /* D. Placement aléatoire : N cases distinctes, décroissantes, dans [0, L) ; même graine,
       même placement ; N = L donne toutes les cases. */
    params_default(&params);
    params.ring = true;
    params.alpha = 0.0;
    params.start = START_RANDOM;
    for (uint64_t seed = 1; seed <= 50; seed++) {
        params.seed = seed;
        for (int n = 0; n <= params.road_length; n += 7) {
            params.initial_count = n;
            int c1[ROAD_LENGTH_MAX], c2[ROAD_LENGTH_MAX];
            int k1 = initial_positions(&params, c1);
            int k2 = initial_positions(&params, c2);
            CHECK(k1 == n && k2 == n, "D, graine %llu : %d cases pour N = %d", (unsigned long long)seed, k1, n);
            for (int k = 0; k < k1; k++) {
                CHECK(c1[k] == c2[k], "D, graine %llu : placement non reproductible", (unsigned long long)seed);
                CHECK(c1[k] >= 0 && c1[k] < params.road_length, "D : case %d hors route", c1[k]);
                CHECK(k == 0 || c1[k] < c1[k - 1], "D : cases non strictement décroissantes");
            }
        }
    }
    params.initial_count = params.road_length;
    int all[ROAD_LENGTH_MAX];
    int k_all = initial_positions(&params, all);
    for (int k = 0; k < k_all; k++) {
        CHECK(all[k] == params.road_length - 1 - k, "D, N = L : case %d en position %d", all[k], k);
    }

    /* E. Bouchon : N véhicules à l'arrêt sur les cases N − 1, …, 0. */
    params_default(&params);
    params.start = START_JAM;
    params.initial_count = 4;
    int jam[ROAD_LENGTH_MAX];
    CHECK(initial_positions(&params, jam) == 4 && jam[0] == 3 && jam[3] == 0, "E, bouchon");

    /* F. Conservation sur l'anneau : L = 40, N = 15, p = 0.3, 2 000 pas. Le nombre de
       véhicules reste N, aucune arrivée ni sortie ; avec -DVERIFS, step_end vérifie aussi
       l'ordre cyclique (V2) et V4. Le nombre de passages ne décroît pas. */
    params_default(&params);
    params.road_length = 40;
    params.ring = true;
    params.alpha = 0.0;
    params.p = 0.3;
    params.start = START_RANDOM;
    params.initial_count = 15;
    params.steps = 2000;
    state_init(&state, &params);
    state_start(&state);
    long last = 0;
    for (long t = 0; t < params.steps; t++) {
        sim_step(&state);
        CHECK(state_active_count(&state) == 15, "F, t=%ld : %d véhicules", state.t, state_active_count(&state));
        CHECK(state.passages >= last, "F, t=%ld : passages en baisse", state.t);
        last = state.passages;
    }
    CHECK(state.arrivals == 0 && state.entries == 0 && state.exits == 0 && state.placed == 15,
          "F : compteurs de route ouverte non nuls");
    printf("  F : %ld passages en %ld pas (N = 15, L = 40, p = 0.3)\n", state.passages, params.steps);
    state_free(&state);

    return check_report("test_anneau (D29)");
}
