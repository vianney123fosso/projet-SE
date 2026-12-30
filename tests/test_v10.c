#include "check.h"
#include "modele/sim.h"

/* V10 : α = 1, p = 0, v_inj = v_max. V1 tient (assert de grid_rebuild) et aucun véhicule
   n'a v' < v au pas qui suit son entrée (D21). */
int main(void) {
    Params params;
    params_default(&params);
    params.alpha = 1.0;
    params.p = 0.0;
    params.v_inj = params.v_max;
    params.steps = 500;

    State state;
    state_init(&state, &params);

    int n = params.road_length;
    long watched_id[ROAD_LENGTH_MAX]; /* véhicule entré au pas précédent, par emplacement */
    int watched_v[ROAD_LENGTH_MAX];
    for (int i = 0; i < n; i++) {
        watched_id[i] = 0;
    }

    long checked = 0;
    while (state.t < params.steps) {
        long first_new_id = state.next_id;
        sim_step(&state);

        for (int i = 0; i < n; i++) {
            const Vehicle *car = &state.vehicles[i];
            if (watched_id[i] != 0) {
                CHECK(car->active && car->id == watched_id[i], "emplacement %d : véhicule perdu", i);
                CHECK(car->v >= watched_v[i], "id %ld : v = %d après une entrée à v = %d",
                      car->id, car->v, watched_v[i]);
                checked++;
                watched_id[i] = 0;
            }
            if (car->active && car->id >= first_new_id) {
                watched_id[i] = car->id;
                watched_v[i] = car->v;
            }
        }
    }
    printf("  %ld entrées contrôlées, %ld arrivées perdues (file pleine)\n", checked, state.lost);
    CHECK(checked > 0, "aucune entrée contrôlée");

    state_free(&state);
    return check_report("test_v10 (entrée)");
}
