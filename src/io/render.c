/* Rôle : affichage texte de la route.
 * Décisions : D18.
 * Invariants : ne modifie pas l'état.
 * Fonctions clés : render_line, render_line_proc, render_gaps.
 */
#include "io/render.h"
#include <assert.h>
#include <stdio.h>

/* Voie 0 seule, ou voie donnée : '.' vide, chiffre = vitesse, 'A' ambulance. */
static void render_lane(const State *state, int lane, char *buf) {
    assert(state != NULL && buf != NULL);
    const Params *params = state->params;

    for (int c = 0; c < params->road_length; c++) {
        int x = lane * params->road_length + c;
        int i = state->occ[x];
        if (i == CELL_FREE) {
            buf[c] = '.';
        } else {
            const Vehicle *car = &state->vehicles[i];
            assert(car->active && car->x == x);
            assert(car->v >= 0 && car->v <= 9);
            buf[c] = car->cls == VEH_CLASS_AMBULANCE ? 'A' : (char)('0' + car->v);
        }
    }
    buf[params->road_length] = '\0';
}

void render_road(const State *state, char *buf) {
    render_lane(state, 0, buf);
}

static void print_status(const State *state) {
    char road[ROAD_LENGTH_MAX + 1];

    printf("t=%4ld |", state->t);
    if (state->params->giratoire) {
        /* Anneau seul, voie intérieure puis extérieure ; les branches se voient dans visu. */
        for (int lane = 1; lane >= 0; lane--) {
            for (int c = 0; c < GIR_RING; c++) {
                int i = state->occ[lane * GIR_RING + c];
                putchar(i == CELL_FREE ? '.' : '0' + state->vehicles[i].v);
            }
            putchar('|');
        }
        printf(" presents=%d file=%d sortis=%ld perdus=%ld", state_active_count(state),
               state_queue_total(state), state->exits, state->lost);
        return;
    }
    /* Voie de gauche d'abord. */
    for (int lane = state->params->lanes - 1; lane >= 0; lane--) {
        render_lane(state, lane, road);
        printf("%s|", road);
    }
    if (state->params->ring) {
        /* D29 : ni file, ni sortie, ni perte ; le débit se lit sur les passages en x = 0. */
        printf(" anneau=%d passages=%ld", state_active_count(state), state->passages);
        return;
    }
    printf(" route=%d file=%d sortis=%ld perdus=%ld",
           state_active_count(state), state_queue_total(state), state->exits, state->lost);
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
