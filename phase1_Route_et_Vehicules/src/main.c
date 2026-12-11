#include "render.h"
#include "sim.h"

/* Démonstration de la sous-tâche 2.4 : trajectoires bruitées (p > 0), sans arrivées.
   Configuration et p provisoires : un véhicule toutes les 3 cases, à l'arrêt ; p = 0.3
   (valeur des essais V11 de la phase 3). Les scénarios V5 à V7 sont dans tests/. */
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

    render_line(&state);
    while (state.t < params.steps && state_active_count(&state) > 0) {
        sim_step(&state);
        render_line(&state);
    }

    state_free(&state);
    return 0;
}
