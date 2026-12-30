#include "check.h"
#include "modele/sim.h"
#include <math.h>

/* V9 : T = 10 000, α ∈ {0.1, 0.5, 0.9}. Critère : |arrivees / T − α| ≤ 3 √(α(1 − α) / T). */
int main(void) {
    const double alphas[] = {0.1, 0.5, 0.9};
    const long steps = 10000;

    for (int k = 0; k < 3; k++) {
        Params params;
        params_default(&params);
        params.alpha = alphas[k];
        params.steps = steps;

        State state;
        state_init(&state, &params);
        while (state.t < steps) {
            sim_step(&state);
        }

        double rate = (double)state.arrivals / (double)steps;
        double bound = 3.0 * sqrt(alphas[k] * (1.0 - alphas[k]) / (double)steps);
        printf("  α = %.1f : arrivées / T = %.4f, écart %.4f, borne %.4f\n",
               alphas[k], rate, fabs(rate - alphas[k]), bound);
        CHECK(fabs(rate - alphas[k]) <= bound, "α = %.1f hors de la borne", alphas[k]);
        state_free(&state);
    }
    return check_report("test_v9 (taux d'arrivée)");
}
