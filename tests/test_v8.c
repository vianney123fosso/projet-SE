#include "check.h"
#include "modele/sim.h"

/* V8 : α = 0, la route se vide et reste vide. Départ : un véhicule toutes les 3 cases,
   p = 0.3 (configuration de démonstration, provisoire). */
int main(void) {
    Params params;
    params_default(&params);
    params.p = 0.3;
    params.alpha = 0.0;

    State state;
    state_init(&state, &params);
    for (int x = 0; x < params.road_length; x += 3) {
        state_place(&state, x, 0);
    }
    grid_rebuild(&state);

    long emptied_at = -1;
    for (long t = 0; t < 200; t++) {
        sim_step(&state);
        int active = state_active_count(&state);
        if (emptied_at < 0 && active == 0) {
            emptied_at = state.t;
        }
        if (emptied_at >= 0) {
            CHECK(active == 0, "t=%ld : %d véhicules après vidage à t=%ld", state.t, active, emptied_at);
        }
    }
    CHECK(emptied_at >= 0, "la route ne s'est pas vidée en 200 pas");
    CHECK(state.arrivals == 0 && state.entries == 0, "arrivées ou entrées avec α = 0");
    printf("  route vide à t = %ld\n", emptied_at);

    state_free(&state);
    return check_report("test_v8 (α = 0)");
}
