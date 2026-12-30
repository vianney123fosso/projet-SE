#include "check.h"
#include "io/render.h"
#include "modele/sim.h"
#include <string.h>

#define STEPS 50

/* Configuration de démonstration (provisoire) : un véhicule toutes les 3 cases, à l'arrêt. */
static void run(uint64_t seed, char out[STEPS + 1][ROAD_LENGTH_MAX + 1]) {
    Params params;
    params_default(&params);
    params.p = 0.3; /* valeur des essais V11 de la phase 3 */
    params.alpha = 0.0;
    params.seed = seed;

    State state;
    state_init(&state, &params);
    for (int x = 0; x < params.road_length; x += 3) {
        state_place(&state, x, 0);
    }
    grid_rebuild(&state);

    for (int t = 0; t <= STEPS; t++) {
        render_road(&state, out[t]);
        if (t < STEPS) {
            sim_step(&state);
        }
    }
    state_free(&state);
}

static char first[STEPS + 1][ROAD_LENGTH_MAX + 1];
static char second[STEPS + 1][ROAD_LENGTH_MAX + 1];

/* V7 : même graine, mêmes trajectoires. */
int main(void) {
    run(1, first);
    run(1, second);
    for (int t = 0; t <= STEPS; t++) {
        CHECK(strcmp(first[t], second[t]) == 0, "t=%d : %s / %s", t, first[t], second[t]);
    }
    return check_report("test_v7 (même graine)");
}
