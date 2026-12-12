#include "cli.h"
#include "output.h"
#include "render.h"
#include "sim.h"

/* Simulation séquentielle (tâche 2) : référence de la phase 3 (D28). */
int main(int argc, char **argv) {
    Params params;
    const char *dir;
    cli_parse(argc, argv, &params, &dir);

    Output out;
    if (output_open(&out, dir, &params) != 0) {
        return 1;
    }

    State state;
    state_init(&state, &params);
    state_start(&state);

    render_line(&state);
    output_write(&out, &state);
    while (state.t < params.steps) {
        sim_step(&state);
        render_line(&state);
        output_write(&out, &state);
    }

    state_free(&state);
    return output_close(&out) == 0 ? 0 : 1;
}
