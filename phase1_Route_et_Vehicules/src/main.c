#include "cli.h"
#include "interrupt.h"
#include "output.h"
#include "render.h"
#include "sim.h"
#include <stdio.h>

/* Simulation séquentielle (tâche 2) : référence de la phase 3 (D28). */
int main(int argc, char **argv) {
    Params params;
    const char *dir;
    cli_parse(argc, argv, &params, &dir);

    if (interrupt_install() != 0) {
        return 1;
    }

    Output out;
    if (output_open(&out, dir, &params) != 0) {
        return 1;
    }

    State state;
    state_init(&state, &params);
    state_start(&state);

    render_line(&state);
    output_write(&out, &state);
    while (state.t < params.steps && interrupt_count == 0) {
        sim_step(&state);
        render_line(&state);
        output_write(&out, &state);
    }

    /* Même fin que sim_proc sur Ctrl-C (D37) : pas terminé, fichiers complets, code 0. */
    if (interrupt_count > 0) {
        fprintf(stderr, "interruption (SIGINT) à t = %ld : arrêt propre\n", state.t);
    }
    state_free(&state);
    return output_close(&out) == 0 ? 0 : 1;
}
