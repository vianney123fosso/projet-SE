#include "check.h"
#include "modele/sim.h"

/* V6 : un véhicule, p = 0, valeurs de la tâche 1 (L = 50, v_max = 5).
   Positions attendues 0, 1, 3, 6, 10, 15 … 45, sortie à t = 12. */
int main(void) {
    Params params;
    params_default(&params);
    params.road_length = 50;
    params.v_max = 5;
    params.p = 0.0;
    params.alpha = 0.0;

    State state;
    state_init(&state, &params);
    int slot = state_place(&state, 0, 0);
    grid_rebuild(&state);

    const int expected_x[] = {0, 1, 3, 6, 10, 15, 20, 25, 30, 35, 40, 45};
    for (int t = 0; t < 12; t++) {
        const Vehicle *car = &state.vehicles[slot];
        int expected_v = t < 5 ? t : 5;
        CHECK(car->active, "t=%d : véhicule inactif", t);
        CHECK(car->x == expected_x[t], "t=%d : x = %d, attendu %d", t, car->x, expected_x[t]);
        CHECK(car->v == expected_v, "t=%d : v = %d, attendu %d", t, car->v, expected_v);
        sim_step(&state);
    }
    CHECK(state.t == 12 && !state.vehicles[slot].active && state.exits == 1,
          "sortie attendue à t = 12");

    state_free(&state);
    return check_report("test_v6");
}
