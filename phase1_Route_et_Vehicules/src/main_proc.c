#define _POSIX_C_SOURCE 200809L /* sigaction avec -std=c11 */

#include "cli.h"
#include "output.h"
#include "proc.h"
#include "render.h"
#include <signal.h>
#include <stdio.h>
#include <string.h>

/* Ctrl-C : indicateur testé entre deux pas, puis fin normale (spec de la phase 3, §4). */
static volatile sig_atomic_t interrupted = 0;

static void on_sigint(int sig) {
    (void)sig;
    interrupted = 1;
}

/* Simulation multiprocessus (phase 3) : un processus par véhicule, mêmes sorties que ./sim. */
int main(int argc, char **argv) {
    Params params;
    const char *dir;
    cli_parse(argc, argv, &params, &dir);

    /* Gestionnaire installé avant le premier fork (R2). Pas de SA_RESTART : les attentes
       interrompues sont relancées explicitement (R1). */
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = on_sigint;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGINT, &sa, NULL) != 0) {
        perror("sigaction");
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
    while (shared->state.t < params.steps && !interrupted) {
        if (proc_step(shared) != 0) {
            status = 1;
            break;
        }
        render_line_proc(&shared->state, shared->alive);
        output_write(&out, &shared->state);
    }

    if (interrupted) {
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
