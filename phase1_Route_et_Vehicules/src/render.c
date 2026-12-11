#include "render.h"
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

/* Une ligne par pas (tâche 2, §7). */
void render_line(const State *state) {
    assert(state != NULL);
    char road[ROAD_LENGTH_MAX + 1];

    render_road(state, road);
    printf("t=%4ld |%s| route=%d file=%d sortis=%ld perdus=%ld\n",
           state->t, road, state_active_count(state), state->queue, state->exits, state->lost);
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
               gap(state->occ, params->road_length, car->x, params->v_max));
    }
}
