/* Rôle : programme ./sim, version séquentielle.
 * Décisions : D28, D37.
 * Invariants : sorties identiques à ./sim_proc.
 * Fonctions clés : main.
 */
#include "io/cli.h"
#include "obs/feed.h"
#include "se/interrupt.h"
#include "io/output.h"
#include "io/render.h"
#include "modele/sim.h"
#include <stdio.h>

/* Simulation séquentielle (tâche 2) : référence de la phase 3 (D28). */
int main(int argc, char **argv) {
    Params params;
    Options options;
    cli_parse(argc, argv, &params, &options);

    if (interrupt_install() != 0) {
        return 1;
    }

    Output out;
    if (output_open(&out, options.dir, &params) != 0) {
        return 1;
    }
    Feed feed;
    if (feed_open(&feed, &params, &options) != 0) {
        output_close(&out);
        return 1;
    }

    out.summary = params.steps == 0 && options.consumer != NULL && !options.full_trace;

    State state;
    state_init(&state, &params);
    state_start(&state);

    render_line(&state);
    output_write(&out, &state);
    feed_publish(&feed, &state, 0);
    while ((params.steps == 0 || state.t < params.steps) && interrupt_count == 0) {
        int action = feed_step_begin(&feed, &params, state.t, out.counters);
        if (action == FEED_STOP) {
            break;
        }
        if (action == FEED_RESET) {
            output_reset(&out, &state);
            state_free(&state);
            state_init(&state, &params);
            state_start(&state);
        } else {
            sim_step(&state);
        }
        render_line(&state);
        output_write(&out, &state);
        feed_publish(&feed, &state, 0);
    }

    /* Même fin que sim_proc sur Ctrl-C (D37) : pas terminé, fichiers complets, code 0. */
    if (interrupt_count > 0) {
        fprintf(stderr, "interruption (SIGINT) à t = %ld : arrêt propre\n", state.t);
    }
    int cause = interrupt_count > 0 ? OBS_END_INTERRUPTED : OBS_END_NORMAL;
    /* Les CSV d'abord : complets même si la fenêtre d'affichage reste ouverte longtemps. */
    output_finish(&out, &state);
    int status = output_close(&out) == 0 ? 0 : 1;
    if (feed_close(&feed, cause) != 0) {
        status = 1;
    }
    state_free(&state);
    return status;
}
