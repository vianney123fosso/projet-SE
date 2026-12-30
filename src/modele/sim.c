/* Rôle : moteur de simulation du trafic sur graphe de cellules (route 1 voie et anneau).
 * Décisions : D13 à D21, D27, D29, D40.
 * Invariants : V1 (exclusion), V2 (ordre relatif), V3 (bornes vitesse), V4 (conservation).
 * Fonctions clés : sim_step, new_velocity, vehicle_compute, vehicle_move, step_end.
 */
#include "modele/sim.h"
#include "modele/alea.h"
#include "modele/topo.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

void params_default(Params *params) {
    assert(params != NULL);

    params->road_length = ROAD_LENGTH_DEFAULT;
    params->v_max = V_MAX_DEFAULT;
    params->p = 0.0;
    params->alpha = 0.3;
    params->v_inj = 0;
    params->queue_max = 10;
    params->steps = 50;
    params->seed = 1;
    params->ring = false;
    params->start = START_EMPTY;
    params->initial_count = 0;
    params->warmup = 0;
}

void params_check(const Params *params) {
    assert(params != NULL);

    assert(params->road_length >= 1 && params->road_length <= MAX_CELLS);
    assert(params->v_max >= 1 && params->v_max <= V_MAX_LIMIT);
    assert(params->p >= 0.0 && params->p <= 1.0);
    assert(params->alpha >= 0.0 && params->alpha <= 1.0);
    assert(params->v_inj >= 0 && params->v_inj <= params->v_max);
    assert(params->queue_max >= 0);
    assert(params->start >= START_EMPTY && params->start <= START_JAM);
    assert(params->initial_count >= 0 && params->initial_count <= params->road_length);
    assert(params->warmup >= 0 && params->warmup <= params->steps);
    /* D29 : pas d'arrivée en mode anneau. */
    assert(!params->ring || params->alpha == 0.0);
    assert(params->steps >= 0);
}

static void *alloc_or_die(size_t count, size_t size) {
    void *ptr = calloc(count, size);
    if (ptr == NULL) {
        fprintf(stderr, "erreur : allocation de %zu éléments impossible\n", count);
        exit(EXIT_FAILURE);
    }
    return ptr;
}

void state_init(State *state, const Params *params) {
    assert(state != NULL);
    params_check(params);
    size_t n = (size_t)params->road_length;

    /* D19 : N_MAX = L, une seule allocation au départ. */
    state_attach(state, params, alloc_or_die(n, sizeof(Vehicle)), alloc_or_die(n, sizeof(int)),
                 alloc_or_die(n, sizeof(int)), alloc_or_die(n, sizeof(long)),
                 alloc_or_die(n, sizeof(long)));
}

/* Initialise l'état sur des tableaux fournis, de taille >= L (mémoire partagée, D24). */
void state_attach(State *state, const Params *params, Vehicle *vehicles, int *occ, int *vnew,
                  long *order_before, long *order_after) {
    assert(state != NULL);
    params_check(params);
    int n = params->road_length;

    state->params = params;
    topo_route_build(&state->graph, params);
    state->t = 0;
    state->vehicles = vehicles;
    state->occ = occ;
    state->vnew = vnew;
    state->order_before = order_before;
    state->order_after = order_after;
    state->order_count = 0;
    state->queue = 0;
    state->next_id = 1;
    state->arrivals = 0;
    state->entries = 0;
    state->exits = 0;
    state->lost = 0;
    state->passages = 0;
    state->placed = 0;

    for (int i = 0; i < n; i++) {
        state->vehicles[i].active = false;
        state->occ[i] = CELL_FREE;
    }
}

void state_free(State *state) {
    assert(state != NULL);

    free(state->vehicles);
    free(state->occ);
    free(state->vnew);
    free(state->order_before);
    free(state->order_after);
    state->vehicles = NULL;
    state->occ = NULL;
    state->vnew = NULL;
    state->order_before = NULL;
    state->order_after = NULL;
}

/* Active un emplacement libre de la réserve en case x (libre), avec un nouvel id (D19, D27). */
static int activate(State *state, int x, int v) {
    for (int i = 0; i < state->params->road_length; i++) {
        if (!state->vehicles[i].active) {
            state->vehicles[i].id = state->next_id++;
            state->vehicles[i].x = x;
            state->vehicles[i].v = v;
            state->vehicles[i].active = true;
            state->occ[x] = i;
            return i;
        }
    }

    assert(false);
    return -1;
}

/* Placement manuel d'une configuration initiale (tests). Renvoie l'indice dans la réserve. */
int state_place(State *state, int x, int v) {
    assert(state != NULL);
    const Params *params = state->params;
    assert(x >= 0 && x < params->road_length);
    assert(v >= 0 && v <= params->v_max);
    assert(state->occ[x] == CELL_FREE);

    int i = activate(state, x, v);
    state->placed++;
    return i;
}

/* Configuration de départ choisie par params->start, à l'arrêt. */
void state_start(State *state) {
    assert(state != NULL);
    int cells[MAX_CELLS];
    int count = initial_positions(state->params, cells);
    for (int k = 0; k < count; k++) {
        state_place(state, cells[k], 0);
    }
    grid_rebuild(state);
}

void grid_rebuild(State *state) {
    assert(state != NULL);
    int n = state->params->road_length;

    for (int c = 0; c < n; c++) {
        state->occ[c] = CELL_FREE;
    }

    for (int i = 0; i < n; i++) {
        const Vehicle *car = &state->vehicles[i];
        if (!car->active) {
            continue;
        }
        assert(car->x >= 0 && car->x < n);
        /* V1 : au plus un véhicule par case (D15). */
        assert(state->occ[car->x] == CELL_FREE);
        state->occ[car->x] = i;
    }
}

int state_active_count(const State *state) {
    assert(state != NULL);

    int count = 0;
    for (int i = 0; i < state->params->road_length; i++) {
        if (state->vehicles[i].active) {
            count++;
        }
    }
    return count;
}

int gap(const Graph *graph, const int *occ, int x, int v_max) {
    return graph_gap(graph, occ, x, v_max);
}

/* Cases occupées au départ, de l'aval vers l'amont (ids croissants de l'avant vers l'arrière). */
int initial_positions(const Params *params, int *cells) {
    assert(params != NULL && cells != NULL);
    int n = params->road_length;
    int count = 0;

    switch (params->start) {
    case START_EMPTY:
        break;
    case START_FULL:
        count = n;
        for (int k = 0; k < n; k++) {
            cells[k] = n - 1 - k;
        }
        break;
    case START_JAM:
        count = params->initial_count;
        for (int k = 0; k < count; k++) {
            cells[k] = count - 1 - k;
        }
        break;
    case START_RANDOM: {
        int pool[MAX_CELLS];
        for (int c = 0; c < n; c++) {
            pool[c] = c;
        }
        count = params->initial_count;
        for (int k = 0; k < count; k++) {
            double u = tirage(params->seed, PLACEMENT_DRAW_ID, (uint64_t)k);
            int j = k + (int)(u * (double)(n - k));
            assert(j >= k && j < n);
            int tmp = pool[k];
            pool[k] = pool[j];
            pool[j] = tmp;
        }
        for (int k = 1; k < count; k++) {
            int c = pool[k];
            int m = k - 1;
            while (m >= 0 && pool[m] < c) {
                pool[m + 1] = pool[m];
                m--;
            }
            pool[m + 1] = c;
        }
        for (int k = 0; k < count; k++) {
            cells[k] = pool[k];
        }
        break;
    }
    default:
        assert(false);
    }
    return count;
}

/* Nouvelle vitesse d'un véhicule (D4) sur l'état à t, tirage u = tirage(graine, id, t) (D27). */
int new_velocity(const Vehicle *car, const Graph *graph, const int *occ,
                 const Params *params, double u) {
    assert(car != NULL && graph != NULL && occ != NULL && params != NULL);
    assert(u >= 0.0 && u < 1.0);
    assert(car->active);
    assert(car->v >= 0 && car->v <= params->v_max);

    int v = car->v + 1;
    if (v > params->v_max) {
        v = params->v_max;
    }

    int g = gap(graph, occ, car->x, params->v_max);
    if (v > g) {
        v = g;
    }

    if (u < params->p && v > 0) {
        v -= 1;
    }

    assert(v >= 0 && v <= params->v_max);
    assert(v <= g);
    return v;
}

#ifdef VERIFS
static int list_order(const State *state, long *ids) {
    int count = 0;
    for (int c = 0; c < state->params->road_length; c++) {
        int i = state->occ[c];
        if (i != CELL_FREE) {
            ids[count++] = state->vehicles[i].id;
        }
    }
    return count;
}
#endif

void step_begin(State *state) {
    assert(state != NULL);
#ifdef VERIFS
    state->order_count = list_order(state, state->order_before);
#endif
}

void vehicle_compute(State *state, int i) {
    assert(state != NULL);
    const Vehicle *car = &state->vehicles[i];
    assert(car->active);

    double u = tirage(state->params->seed, (uint64_t)car->id, (uint64_t)state->t);
    state->vnew[i] = new_velocity(car, &state->graph, state->occ, state->params, u);
}

int vehicle_move(State *state, int i) {
    assert(state != NULL);
    Vehicle *car = &state->vehicles[i];
    assert(car->active);

    int v = state->vnew[i];
    int32_t c = car->x;
    bool wrapped = false;
    for (int step = 0; step < v; step++) {
        int32_t nxt = state->graph.cells[c].next;
        if (nxt < 0) {
            car->v = v;
            car->active = false;
            return MOVE_EXITED;
        }
        if (state->graph.ring && nxt == 0) {
            wrapped = true;
        }
        c = nxt;
    }
    car->x = c;
    car->v = v;
    return wrapped ? MOVE_WRAPPED : MOVE_ON_ROAD;
}

int step_end(State *state) {
    assert(state != NULL);
    const Params *params = state->params;

    grid_rebuild(state);

#ifdef VERIFS
    int count_after = list_order(state, state->order_after);
    if (params->ring) {
        int count = state->order_count;
        assert(count_after == count);
        int k0 = 0;
        while (k0 < count && state->order_before[k0] != state->order_after[0]) {
            k0++;
        }
        assert(count == 0 || k0 < count);
        for (int k = 0; k < count; k++) {
            assert(state->order_after[k] == state->order_before[(k0 + k) % count]);
        }
    } else {
        assert(count_after <= state->order_count);
        for (int k = 0; k < count_after; k++) {
            assert(state->order_after[k] == state->order_before[k]);
        }
    }
#endif

    if (!params->ring && tirage(params->seed, 0, (uint64_t)state->t) < params->alpha) {
        state->arrivals++;
        if (state->queue < params->queue_max) {
            state->queue++;
        } else {
            state->lost++;
        }
    }

    int entered = -1;
    if (!params->ring && state->occ[0] == CELL_FREE && state->queue > 0) {
        int g = gap(&state->graph, state->occ, 0, params->v_max);
        int v = params->v_inj < g ? params->v_inj : g;
        entered = activate(state, 0, v);
        state->queue--;
        state->entries++;
    }

#ifdef VERIFS
    assert(state->arrivals == state->entries + state->queue + state->lost);
    assert(state->entries + state->placed == state->exits + state_active_count(state));
#endif
    assert(state->queue >= 0 && state->queue <= params->queue_max);

    state->t++;
    return entered;
}

void entry_cancel(State *state, int slot) {
    assert(state != NULL);
    Vehicle *car = &state->vehicles[slot];
    assert(car->active && car->x == 0 && state->occ[0] == slot);
    assert(car->id == state->next_id - 1);

    car->active = false;
    state->occ[0] = CELL_FREE;
    state->next_id--;
    state->queue++;
    state->entries--;
    assert(state->queue <= state->params->queue_max);
}

void sim_step(State *state) {
    assert(state != NULL);
    int n = state->params->road_length;

    step_begin(state);

    for (int i = 0; i < n; i++) {
        if (state->vehicles[i].active) {
            vehicle_compute(state, i);
        }
    }

    for (int i = 0; i < n; i++) {
        if (!state->vehicles[i].active) {
            continue;
        }
        int moved = vehicle_move(state, i);
        if (moved == MOVE_EXITED) {
            state->exits++;
        }
        if (moved != MOVE_ON_ROAD) {
            state->passages++;
        }
    }

    step_end(state);
}
