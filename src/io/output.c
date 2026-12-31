/* Rôle : écriture de trace.csv et compteurs.csv.
 * Décisions : D28, D29, B16.
 * Invariants : tri par id, paramètres et graine en en-tête.
 * Fonctions clés : output_open, output_write, output_close.
 */
#include "io/output.h"
#include <assert.h>
#include <inttypes.h>
#include <stdlib.h>

/* Paramètres et graine en tête de chaque fichier (règles du code : données rejouables).
   %.15g : une valeur saisie avec au plus 15 chiffres significatifs se relit à l'identique. */
static void write_header(FILE *f, const Params *params) {
    static const char *const start_names[] = {"vide", "pleine", "aleatoire", "bouchon"};
    fprintf(f, "# tache 2 ; L=%d v_max=%d p=%.15g alpha=%.15g v_inj=%d Q_max=%d T=%ld graine=%" PRIu64
               " ; anneau=%d depart=%s N=%d T0=%ld",
            params->road_length, params->v_max, params->p, params->alpha, params->v_inj,
            params->queue_max, params->steps, params->seed, params->ring ? 1 : 0,
            start_names[params->start], params->initial_count, params->warmup);
    if (params->lanes > 1) {
        fprintf(f, " ; voies=%d gamma=%.15g injection=%ld:%d priorite=%d", params->lanes,
                params->gamma, params->inject_t, params->inject_lane, params->priority ? 1 : 0);
    }
    if (params->giratoire) {
        fprintf(f, " ; giratoire n=%d N=%d L_e=%d L_s=%d priorite_anneau=%d sortie=%s"
                   " rabattement=%d",
                GIR_BRANCHES, GIR_RING, BRANCH_LEN_IN, BRANCH_LEN_OUT, params->ring_priority,
                params->exit_lap ? "tour" : "attente", params->fold_lap);
        /* Absent au témoin sans piétons : ses fichiers restent ceux de la tâche 8. */
        if (params->beta > 0.0 || params->guarantee || params->tolerant || params->antifamine ||
            params->rule_c3) {
            fprintf(f, " ; beta=%.15g tau_p=%d Q_p=%d garantie=%d tolerante=%d antifamine=%d"
                       " regle_c3=%d epsilon=%.15g H=%d",
                    params->beta, params->tau_p, params->q_p, params->guarantee,
                    params->tolerant, params->antifamine, params->rule_c3, params->tol_eps,
                    params->tol_horizon);
        }
    }
    fprintf(f, "\n");
}

static FILE *open_in(const char *dir, const char *name) {
    char path[4096];
    int len = snprintf(path, sizeof path, "%s/%s", dir, name);
    if (len < 0 || (size_t)len >= sizeof path) {
        fprintf(stderr, "erreur : chemin trop long : %s/%s\n", dir, name);
        return NULL;
    }
    FILE *f = fopen(path, "we");   /* e : O_CLOEXEC, le consommateur n'en hérite pas (B16) */
    if (f == NULL) {
        perror(path);
    }
    return f;
}

int output_open(Output *out, const char *dir, const Params *params) {
    assert(out != NULL && dir != NULL && params != NULL);

    out->trace = open_in(dir, "trace.csv");
    out->counters = out->trace != NULL ? open_in(dir, "compteurs.csv") : NULL;
    if (out->trace == NULL || out->counters == NULL) {
        if (out->trace != NULL) {
            fclose(out->trace);
        }
        return -1;
    }

    out->summary = false;
    write_header(out->trace, params);
    fprintf(out->trace, params->giratoire ? "t,id,cellule,v,lane,dest\n"
                        : params->lanes > 1 ? "t,id,x,v,lane\n" : "t,id,x,v\n");
    write_header(out->counters, params);
    fprintf(out->counters, "t,arrivees,entrees,sorties,perdues,file,sur_route,passages\n");
    return 0;
}

static int compare_by_id(const void *a, const void *b) {
    const Vehicle *va = *(const Vehicle *const *)a;
    const Vehicle *vb = *(const Vehicle *const *)b;
    return (va->id > vb->id) - (va->id < vb->id);
}

static void write_counters(Output *out, const State *state, int count) {
    fprintf(out->counters, "%ld,%ld,%ld,%ld,%ld,%d,%d,%ld\n", state->t, state->arrivals,
            state->entries, state->exits, state->lost, state_queue_total(state), count,
            state->passages);
}

void output_write(Output *out, const State *state) {
    assert(out != NULL && state != NULL);

    /* D29 : les pas de mise en régime (t < T0) ne sont pas écrits. */
    if (out->summary || state->t < state->params->warmup) {
        return;
    }

    /* Tri par id dans chaque pas (§7) : l'ordre des emplacements n'est pas celui des id. */
    const Vehicle *active[ROAD_LENGTH_MAX];
    int count = 0;
    for (int i = 0; i < params_cells(state->params); i++) {
        if (state->vehicles[i].active) {
            active[count++] = &state->vehicles[i];
        }
    }
    qsort(active, (size_t)count, sizeof active[0], compare_by_id);

    for (int k = 0; k < count; k++) {
        if (state->params->giratoire) {
            fprintf(out->trace, "%ld,%ld,%d,%d,%d,%d\n", state->t, active[k]->id, active[k]->x,
                    active[k]->v, state->graph.cells[active[k]->x].lane, active[k]->dest);
        } else if (state->params->lanes > 1) {
            int length = state->params->road_length;
            fprintf(out->trace, "%ld,%ld,%d,%d,%d\n", state->t, active[k]->id, active[k]->x % length,
                    active[k]->v, active[k]->x / length);
        } else {
            fprintf(out->trace, "%ld,%ld,%d,%d\n", state->t, active[k]->id, active[k]->x,
                    active[k]->v);
        }
    }
    write_counters(out, state, count);
}

void output_reset(Output *out, const State *state) {
    assert(out != NULL && state != NULL);
    fprintf(out->trace, "# reinitialisation apres t=%ld\n", state->t);
    fprintf(out->counters, "# reinitialisation apres t=%ld\n", state->t);
}

void output_finish(Output *out, const State *state) {
    assert(out != NULL && state != NULL);
    if (out->summary) {
        write_counters(out, state, state_active_count(state));
    }
}

int output_close(Output *out) {
    assert(out != NULL);

    int status = 0;
    if (ferror(out->trace) || fclose(out->trace) != 0) {
        perror("trace.csv");
        status = -1;
    }
    if (ferror(out->counters) || fclose(out->counters) != 0) {
        perror("compteurs.csv");
        status = -1;
    }
    return status;
}
