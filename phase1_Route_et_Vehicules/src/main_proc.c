#include "cli.h"
#include "interrupt.h"
#include "output.h"
#include "proc.h"
#include "render.h"
#include <stdio.h>

/* Simulation multiprocessus (phase 3) : un processus par véhicule, mêmes sorties que ./sim. */
int main(int argc, char **argv) {
    Params params;
    const char *dir;
    cli_parse(argc, argv, &params, &dir);

    /* Gestionnaire installé avant le premier fork (R2). */
    if (interrupt_install() != 0) {
        return 1;
    }

    Output out;
    if (output_open(&out, dir, &params) != 0) {
        return 1;
    }
    Shared *shared = proc_create(&params);
    if (shared == NULL) {
        output_close(&out);
        return 1;
    }

    int status = 0;
    if (proc_start(shared) != 0) {
        fprintf(stderr, "erreur : configuration de départ incomplète (fork)\n");
        proc_abort(shared);
        output_close(&out);
        return 1;
    }
    render_line_proc(&shared->state, shared->alive);
    output_write(&out, &shared->state);
    while (shared->state.t < params.steps && interrupt_count == 0) {
        if (proc_step(shared) != 0) {
            status = 1;
            break;
        }
        render_line_proc(&shared->state, shared->alive);
        output_write(&out, &shared->state);
    }

    if (interrupt_count > 0) {
        fprintf(stderr, "interruption (SIGINT) à t = %ld : arrêt propre\n", shared->state.t);
    }
    printf("echecs_fork=%ld\n", shared->fork_failures);
    if (status != 0) {
        proc_abort(shared);
    } else if (proc_destroy(shared) != 0) {
        status = 1;
    }
    if (output_close(&out) != 0) {
        status = 1;
    }
    return status;
}
