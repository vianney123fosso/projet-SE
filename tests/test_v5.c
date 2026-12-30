#include "check.h"
#include "io/render.h"
#include "modele/sim.h"
#include <string.h>

/* V5 (tâche 2, §6) : L = 10, v_max = 3, p = 0, α = 0. A (5, 2), B (3, 2), C (0, 0). */
int main(void) {
    Params params;
    params_default(&params);
    params.road_length = 10;
    params.v_max = 3;
    params.p = 0.0;
    params.alpha = 0.0;

    State state;
    state_init(&state, &params);
    state_place(&state, 5, 2);
    state_place(&state, 3, 2);
    state_place(&state, 0, 0);
    grid_rebuild(&state);

    /* Écarts à t = 0 (critère de la sous-tâche 2.1). */
    CHECK(gap(&state.graph, state.occ, 5, 3) == 3, "écart de A");
    CHECK(gap(&state.graph, state.occ, 3, 3) == 1, "écart de B");
    CHECK(gap(&state.graph, state.occ, 0, 3) == 2, "écart de C");

    const char *expected[] = {"0..2.2....", ".1..1...3.", "...2..2..."};
    char road[ROAD_LENGTH_MAX + 1];
    for (int t = 0; t <= 2; t++) {
        render_road(&state, road);
        CHECK(strcmp(road, expected[t]) == 0, "t=%d : %s, attendu %s", t, road, expected[t]);
        if (t < 2) {
            sim_step(&state);
        }
    }
    CHECK(state.exits == 1, "sorties à t = 2 : %ld, attendu 1 (A)", state.exits);

    state_free(&state);
    return check_report("test_v5");
}
