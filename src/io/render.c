/* Rôle : affichage texte de la route.
 * Décisions : D18.
 * Invariants : ne modifie pas l'état.
 * Fonctions clés : render_line, render_line_proc, render_gaps.
 */
#include "io/render.h"
#include <assert.h>
#include <stdio.h>

void render_road(const State *state, char *buf) {
    assert(state != NULL && buf != NULL);
    const Params *params = state->params;

    for (int c = 0; c < params->road_length; c++) {
        int i = state->occ[c];
        if (i == CELL_FREE) {
            buf[c] = '.';
        } else {
            const Vehicle *car = &state->vehicles[i];
            assert(car->active && car->x == c);
            assert(car->v >= 0 && car->v <= 9);
            buf[c] = (char)('0' + car->v);
        }
    }
    buf[params->road_length] = '\0';
}

static void print_status(const State *state) {
    char road[ROAD_LENGTH_MAX + 1];

    render_road(state, road);
    if (state->params->ring) {
        /* D29 : ni file, ni sortie, ni perte ; le débit se lit sur les passages en x = 0. */
        printf("t=%4ld |%s| anneau=%d passages=%ld", state->t, road, state_active_count(state),
               state->passages);
        return;
    }
    printf("t=%4ld |%s| route=%d file=%d sortis=%ld perdus=%ld",
           state->t, road, state_active_count(state), state->queue, state->exits, state->lost);
}

/* Une ligne par pas (tâche 2, §7). */
void render_line(const State *state) {
    assert(state != NULL);
    print_status(state);
    printf("\n");
}

/* Même ligne, suivie du nombre de processus véhicules vivants (phase 3, §5). */
void render_line_proc(const State *state, int processes) {
    assert(state != NULL);
    print_status(state);
    printf(" proc=%d\n", processes);
}

/* Écart de chaque véhicule, de l'aval vers l'amont (contrôle de la tâche 2.1). */
void render_gaps(const State *state) {
    assert(state != NULL);
    const Params *params = state->params;

    for (int c = params->road_length - 1; c >= 0; c--) {
        int i = state->occ[c];
        if (i == CELL_FREE) {
            continue;
        }
        const Vehicle *car = &state->vehicles[i];
        printf("  id=%ld x=%d v=%d ecart=%d\n", car->id, car->x, car->v,
               gap(&state->graph, state->occ, car->x, params->v_max));
    }
}
