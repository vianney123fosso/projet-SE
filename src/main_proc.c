/* Rôle : programme ./sim_proc, un processus par véhicule.
 * Décisions : D23 à D26, D33, D37.
 * Invariants : aucun processus restant à la fin.
 * Fonctions clés : main.
 */
#include "io/cli.h"
#include "obs/feed.h"
#include "se/interrupt.h"
#include "io/output.h"
#include "se/proc.h"
#include "io/render.h"
#include <stdio.h>

/* Simulation multiprocessus (phase 3) : un processus par véhicule, mêmes sorties que ./sim. */
int main(int argc, char **argv) {
    Params params;
    Options options;
    cli_parse(argc, argv, &params, &options);

    /* Gestionnaire installé avant le premier fork (R2). */
    if (interrupt_install() != 0) {
        return 1;
    }

    Output out;
    if (output_open(&out, options.dir, &params) != 0) {
        return 1;
    }
    Shared *shared = proc_create(&params);
    if (shared == NULL) {
        output_close(&out);
        return 1;
    }

    /* Fichier -r et consommateur -g avant les véhicules (D33). */
    Feed feed;
    if (feed_open(&feed, &params, &options) != 0) {
        proc_release(shared);
        output_close(&out);
        return 1;
    }

    out.summary = params.steps == 0 && options.consumer != NULL && !options.full_trace;

    int status = 0;
    if (proc_start(shared) != 0) {
        fprintf(stderr, "erreur : configuration de départ incomplète (fork)\n");
        status = 1;
    } else {
        render_line_proc(&shared->state, shared->alive);
        output_write(&out, &shared->state);
        feed_publish(&feed, &shared->state, shared->alive);
    }
    while (status == 0 && (params.steps == 0 || shared->state.t < params.steps) &&
           interrupt_count == 0) {
        /* Entre deux pas, les véhicules attendent : le parent peut changer les réglages. */
        int action = feed_step_begin(&feed, &shared->params, shared->state.t, out.counters);
        if (action == FEED_STOP) {
            break;
        }
        if (action == FEED_RESET) {
            output_reset(&out, &shared->state);
        }
        if ((action == FEED_RESET ? proc_reset(shared) : proc_step(shared)) != 0) {
            status = 1;
            break;
        }
        render_line_proc(&shared->state, shared->alive);
        output_write(&out, &shared->state);
        feed_publish(&feed, &shared->state, shared->alive);
    }

    if (interrupt_count > 0) {
        fprintf(stderr, "interruption (SIGINT) à t = %ld : arrêt propre\n", shared->state.t);
    }
    printf("echecs_fork=%ld\n", shared->fork_failures);

    /* Fin (spec de la tâche 5, §4) : véhicules, fichiers, marqueur et attente du consommateur,
       V12. Une panne l'emporte sur une interruption. */
    int cause = interrupt_count > 0 ? OBS_END_INTERRUPTED : OBS_END_NORMAL;
    if (status != 0) {
        cause = OBS_END_FAULT;
        proc_kill_vehicles(shared);
    } else if (proc_stop_vehicles(shared) != 0) {
        cause = OBS_END_FAULT;
        status = 1;
    }
    output_finish(&out, &shared->state);
    if (output_close(&out) != 0) {
        status = 1;
    }
    if (feed_close(&feed, cause) != 0) {
        status = 1;
    }
    if (proc_check_no_child() != 0) {
        status = 1;
    }
    proc_release(shared);
    return status;
}
