/* Rôle : moteur de simulation du trafic sur graphe de cellules (route 1 voie et anneau).
 * Décisions : D13 à D21, D27, D29, D40.
 * Invariants : V1 (exclusion), V2 (ordre relatif), V3 (bornes vitesse), V4 (conservation).
 * Fonctions clés : sim_step, new_velocity, vehicle_compute, vehicle_move, step_end.
 */
#include "modele/sim.h"
#include "modele/alea.h"
#include "modele/giratoire.h"
#include "modele/pietons.h"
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
    params->lanes = 1;
    params->gamma = 0.0;
    params->inject_t = -1;
    params->inject_lane = 0;
    params->pending_amb = 0;
    params->priority = true;
    params->giratoire = false;
    params->ring_priority = false;
    params->exit_lap = false;
    params->fold_lap = false;
    params->beta = 0.0;
    params->tau_p = PED_WAVE_STEPS;
    params->q_p = PED_QUEUE_MAX;
    params->guarantee = false;
    params->tolerant = false;
    params->antifamine = false;
    params->rule_c3 = false;
    params->tol_eps = TOL_EPSILON_DEFAULT;
    params->tol_horizon = TOL_HORIZON_H;
}

void params_check(const Params *params) {
    assert(params != NULL);

    assert(params->lanes >= 1 && params->lanes <= MAX_LANES);
    assert(params->road_length >= 1 && params_cells(params) <= MAX_CELLS);
    assert(params->gamma >= 0.0 && params->gamma <= 1.0);
    assert(params->inject_lane >= 0 && params->inject_lane < params->lanes);
    assert(params->pending_amb >= 0);
    /* Pas d'entrée en anneau, donc pas d'ambulance. */
    assert(!params->ring || (params->gamma == 0.0 && params->inject_t < 0));
    assert(params->v_max >= 1 && params->v_max <= V_MAX_LIMIT);
    assert(params->p >= 0.0 && params->p <= 1.0);
    assert(params->alpha >= 0.0 && params->alpha <= 1.0);
    assert(params->v_inj >= 0 && params->v_inj <= params->v_max);
    assert(params->queue_max >= 0);
    assert(params->start >= START_EMPTY && params->start <= START_JAM);
    assert(params->initial_count >= 0 && params->initial_count <= params_cells(params));
    assert(params->warmup >= 0 && (params->steps == 0 || params->warmup <= params->steps));
    /* D29 : pas d'arrivée en mode anneau. */
    assert(!params->ring || params->alpha == 0.0);
    assert(params->steps >= 0);
    assert(params->beta >= 0.0 && params->beta <= 1.0);
    assert(params->giratoire || (params->beta == 0.0 && !params->guarantee && !params->tolerant &&
                                 !params->antifamine && !params->rule_c3));
    assert(!(params->guarantee && params->tolerant));
    assert(params->tau_p >= 1 && params->q_p >= 0 && params->tol_horizon >= 1);
    assert(!params->giratoire ||
           (params->lanes == 2 && !params->ring && params->start == START_EMPTY &&
            params->inject_t < 0 && params->queue_max <= GIR_QUEUE_MAX));
}

static void *alloc_or_die(size_t count, size_t size) {
    void *ptr = calloc(count, size);
    if (ptr == NULL) {
        fprintf(stderr, "erreur : allocation de %zu éléments impossible\n", count);
        exit(EXIT_FAILURE);
    }
    return ptr;
}

void state_init(State *state, Params *params) {
    assert(state != NULL);
    params_check(params);
    size_t n = (size_t)params_cells(params);

    /* D19 : N_MAX = L, une seule allocation au départ. */
    state_attach(state, params, alloc_or_die(n, sizeof(Vehicle)), alloc_or_die(n, sizeof(int)),
                 alloc_or_die(n, sizeof(int)), alloc_or_die(n, sizeof(long)),
                 alloc_or_die(n, sizeof(long)));
}

/* Initialise l'état sur des tableaux fournis, de taille >= voies * L (mémoire partagée, D24). */
void state_attach(State *state, Params *params, Vehicle *vehicles, int *occ, int *vnew,
                  long *order_before, long *order_after) {
    assert(state != NULL);
    params_check(params);
    int n = params_cells(params);

    state->params = params;
    topo_build(&state->graph, params);
    state->t = 0;
    state->vehicles = vehicles;
    state->occ = occ;
    state->vnew = vnew;
    state->order_before = order_before;
    state->order_after = order_after;
    state->order_count = 0;
    state->queue = 0;
    state->queue1 = 0;
    for (int l = 0; l < MAX_LANES; l++) {
        state->pending[l] = 0;
    }
    for (int f = 0; f < GIR_FILES; f++) {
        state->gq[f].head = 0;
        state->gq[f].count = 0;
    }
    state->entered_count = 0;
    for (int f = 0; f < PED_FLOWS; f++) {
        state->ped[f] = (PedFlow){0};
        state->ped_intent[f] = (PedIntent){0};
    }
    state->ped_arrivals = 0;
    state->ped_crossed = 0;
    state->ped_lost = 0;
    for (int c = 0; c < GIR_CELLS; c++) {
        state->gate[c] = 0;
    }
    for (int f = 0; f < GIR_FILES; f++) {
        state->entry_wait[f] = 0;
    }
    state->next_id = 1;
    state->arrivals = 0;
    state->entries = 0;
    state->exits = 0;
    state->lost = 0;
    state->passages = 0;
    state->placed = 0;
    state->amb_arrivals = 0;
    state->amb_exits = 0;
    state->amb_time_sum = 0;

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
int state_activate(State *state, int x, int v) {
    for (int i = 0; i < params_cells(state->params); i++) {
        if (!state->vehicles[i].active) {
            state->vehicles[i].id = state->next_id++;
            state->vehicles[i].x = x;
            state->vehicles[i].v = v;
            state->vehicles[i].wait_steps = 0;
            state->vehicles[i].active = true;
            state->vehicles[i].cls = VEH_CLASS_NORMAL;
            state->vehicles[i].injected = false;
            state->vehicles[i].displaced = false;
            state->vehicles[i].yielding = false;
            state->vehicles[i].enter_t = state->t + 1;
            state->vehicles[i].yield_to = 0;
            state->vehicles[i].change = false;
            state->vehicles[i].heir = false;
            state->vehicles[i].v_stay = v;
            state->vehicles[i].amb_seen = 0;
            state->vehicles[i].dest = -1;
            state->vehicles[i].missed = 0;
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
    assert(x >= 0 && x < params_cells(params));
    assert(v >= 0 && v <= params->v_max);
    assert(state->occ[x] == CELL_FREE);

    int i = state_activate(state, x, v);
    state->placed++;
    return i;
}

int state_place_class(State *state, int x, int v, VehicleClass cls) {
    int i = state_place(state, x, v);
    state->vehicles[i].cls = cls;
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
    int n = params_cells(state->params);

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
    for (int i = 0; i < params_cells(state->params); i++) {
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
    int n = params_cells(params);
    int k_lanes = params->lanes;
    int length = params->road_length;
    int count = 0;

    switch (params->start) {
    case START_EMPTY:
        break;
    case START_FULL:
        count = n;
        /* j parcourt (position, voie) ; à une voie, la cellule est j. */
        for (int k = 0; k < n; k++) {
            int j = n - 1 - k;
            cells[k] = (j % k_lanes) * length + j / k_lanes;
        }
        break;
    case START_JAM:
        count = params->initial_count;
        for (int k = 0; k < count; k++) {
            int j = count - 1 - k;
            cells[k] = (j % k_lanes) * length + j / k_lanes;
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
    for (int c = 0; c < params_cells(state->params); c++) {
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

/* Id de la première ambulance derrière x sur sa voie, à au plus r cases ; 0 : aucune. */
static long ambulance_behind(const State *state, int x) {
    const Params *params = state->params;
    int pos = x % params->road_length;
    for (int d = 1; d <= YIELD_RADIUS(params->v_max) && d <= pos; d++) {
        int i = state->occ[x - d];
        if (i != CELL_FREE && state->vehicles[i].cls == VEH_CLASS_AMBULANCE) {
            return state->vehicles[i].id;
        }
    }
    return 0;
}

/* R56 : dépassé quand l'ambulance est strictement devant, ou sortie de la route. */
static bool ambulance_passed(const State *state, long id, int pos) {
    for (int i = 0; i < params_cells(state->params); i++) {
        const Vehicle *car = &state->vehicles[i];
        if (car->active && car->id == id) {
            return car->x % state->params->road_length > pos;
        }
    }
    return true;
}

/* D6, D7, D27 : accélération, écart, puis aléa. */
static int limited_velocity(int v_prev, int cap, int g, double u, double p) {
    int v = v_prev + 1;
    if (v > cap) {
        v = cap;
    }
    if (v > g) {
        v = g;
    }
    if (u < p && v > 0) {
        v -= 1;
    }
    return v;
}

void vehicle_compute(State *state, int i) {
    assert(state != NULL);
    Vehicle *car = &state->vehicles[i];
    assert(car->active);
    const Params *params = state->params;
    double u = tirage(params->seed, (uint64_t)car->id, (uint64_t)state->t);

    if (params->giratoire) {
        gir_compute(state, i, u);
        return;
    }
    if (params->lanes == 1) {
        state->vnew[i] = new_velocity(car, &state->graph, state->occ, params, u);
        return;
    }

    int pos = car->x % params->road_length;
    bool passed = car->displaced && ambulance_passed(state, car->yield_to, pos);
    /* R56 : un véhicule rangé est limité à v_max - 1 tant qu'il n'est pas dépassé. */
    int cap = car->displaced && !passed ? params->v_max - 1 : params->v_max;
    int g = gap(&state->graph, state->occ, car->x, params->v_max);
    int v = limited_velocity(car->v, cap, g, u, params->p);

    car->v_stay = v;
    car->change = false;
    car->heir = false;
    car->amb_seen = 0;
    car->yielding = false;
    state->vnew[i] = v;
    if (!params->priority || car->cls == VEH_CLASS_AMBULANCE) {
        return;
    }

    /* R50 : céder est obligatoire ; R63 : héritage de l'ambulance seule. R52 : retour. */
    car->amb_seen = ambulance_behind(state, car->x);
    car->heir = car->amb_seen != 0 || car->displaced;
    if (car->amb_seen == 0 && !passed) {
        return;
    }
    const Cell *cell = &state->graph.cells[car->x];
    int32_t side = cell->lane == 0 ? cell->left : cell->right;
    assert(side >= 0);
    if (state->occ[side] != CELL_FREE) {
        return;
    }
    /* R53, R55, R62 : v' = min(v + 1, v_max, g, g'), aléa compris ; g = 0 : sur place. */
    int g_side = gap(&state->graph, state->occ, side, params->v_max);
    car->change = true;
    state->vnew[i] = limited_velocity(car->v, cap, g < g_side ? g : g_side, u, params->p);
}

/* Cellule atteinte depuis la position de i, sur la voie demandée ; -1 : sortie. */
static int target_cell(const State *state, int i) {
    const Vehicle *car = &state->vehicles[i];
    const Cell *cell = &state->graph.cells[car->x];
    int32_t c = car->x;
    if (car->change) {
        c = cell->lane == 0 ? cell->left : cell->right;
    }
    for (int step = 0; step < state->vnew[i] && c >= 0; step++) {
        c = state->graph.cells[c].next;
    }
    return c;
}

void step_arbitrate(State *state) {
    assert(state != NULL);
    const Params *params = state->params;
    if (params->giratoire) {
        gir_arbitrate(state);
        return;
    }
    if (params->lanes == 1) {
        return;
    }

    ConflitDemande claims[MAX_VEHICLES];
    int slot[MAX_VEHICLES];
    int winner[MAX_VEHICLES];
    int n = 0;
    for (int i = 0; i < params_cells(params); i++) {
        const Vehicle *car = &state->vehicles[i];
        if (car->active) {
            slot[n] = i;
            claims[n] = (ConflitDemande){car->id, target_cell(state, i),
                                         car->x % params->road_length, car->cls, car->heir};
            n++;
        }
    }
    /* Un perdant renonce au changement de voie, sinon s'arrête une case avant. Sa nouvelle
       cible peut être disputée : on recommence. Les vitesses ne font que baisser, donc la
       boucle termine. */
    while (conflit_arbitrer(claims, n, winner) > 0) {
        for (int k = 0; k < n; k++) {
            if (winner[k] == k) {
                continue;
            }
            int i = slot[k];
            Vehicle *car = &state->vehicles[i];
            if (car->change) {
                car->change = false;
                state->vnew[i] = car->v_stay;
            } else {
                assert(state->vnew[i] > 0);
                state->vnew[i]--;
            }
            claims[k].target_cell = target_cell(state, i);
        }
    }
}

int vehicle_move(State *state, int i) {
    assert(state != NULL);
    Vehicle *car = &state->vehicles[i];
    assert(car->active);
    /* vnew[i] est la vitesse définitive du pas (après arbitrage). */
    car->wait_steps = state->vnew[i] == 0 ? car->wait_steps + 1 : 0;
    if (state->params->giratoire) {
        return gir_move(state, i);
    }

    int v = state->vnew[i];
    int32_t c = car->x;
    if (car->change) {
        int lane = state->graph.cells[c].lane;
        c = lane == 0 ? state->graph.cells[c].left : state->graph.cells[c].right;
        /* R57 : l'héritage s'éteint au retour, seul cas où un rangé change sans ambulance. */
        if (car->displaced) {
            car->displaced = false;
            car->yield_to = 0;
        } else {
            car->displaced = true;
            car->yield_to = car->amb_seen;
        }
        car->change = false;
    }
    bool wrapped = false;
    for (int step = 0; step < v; step++) {
        int32_t nxt = state->graph.cells[c].next;
        if (nxt < 0) {
            car->v = v;
            car->active = false;
            return MOVE_EXITED;
        }
        if (state->graph.ring && nxt % state->params->road_length == 0) {
            wrapped = true;
        }
        c = nxt;
    }
    car->x = c;
    car->v = v;
    return wrapped ? MOVE_WRAPPED : MOVE_ON_ROAD;
}

/* Arrivée et entrée d'une voie (D20, D21, R64). */
static void lane_arrival(State *state, int lane) {
    const Params *params = state->params;
    int *queue = lane == 0 ? &state->queue : &state->queue1;
    uint64_t channel = lane == 0 ? 0 : ARRIVAL1_DRAW_ID;

    if (tirage(params->seed, channel, (uint64_t)state->t) < params->alpha) {
        state->arrivals++;
        if (*queue < params->queue_max) {
            (*queue)++;
        } else {
            state->lost++;
        }
    }
    if (params->inject_t == state->t + 1 && params->inject_lane == lane) {
        state->arrivals++;
        state->pending[lane]++;
    }
}

static void lane_entry(State *state, int lane) {
    Params *params = state->params;
    int *queue = lane == 0 ? &state->queue : &state->queue1;
    int x = lane * params->road_length;

    bool timed = state->pending[lane] > 0;
    bool command = !timed && params->pending_amb > 0;
    bool injected = timed || command;
    if (state->occ[x] != CELL_FREE || (!injected && *queue == 0)) {
        return;
    }
    int g = gap(&state->graph, state->occ, x, params->v_max);
    int i = state_activate(state, x, params->v_inj < g ? params->v_inj : g);
    Vehicle *car = &state->vehicles[i];
    if (injected) {
        if (timed) {
            state->pending[lane]--;
        } else {
            params->pending_amb--;
            state->arrivals++;
        }
        car->cls = VEH_CLASS_AMBULANCE;
        car->injected = true;
    } else {
        (*queue)--;
        if (tirage(params->seed, CLASS_DRAW_ID, (uint64_t)car->id) < params->gamma) {
            car->cls = VEH_CLASS_AMBULANCE;
        }
    }
    if (car->cls == VEH_CLASS_AMBULANCE) {
        state->amb_arrivals++;
    }
    state->entries++;
    state->entered[state->entered_count++] = i;
}

int step_end(State *state) {
    assert(state != NULL);
    const Params *params = state->params;

    grid_rebuild(state);

#ifdef VERIFS
    int count_after = list_order(state, state->order_after);
    if (params->lanes > 1) {
        /* Les changements de voie modifient l'ordre : seul le nombre est contrôlé. */
        assert(params->ring ? count_after == state->order_count
                            : count_after <= state->order_count);
    } else if (params->ring) {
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

    state->entered_count = 0;
    if (params->giratoire) {
        gir_step_end(state);
    } else if (!params->ring) {
        for (int lane = 0; lane < params->lanes; lane++) {
            lane_arrival(state, lane);
        }
        for (int lane = 0; lane < params->lanes; lane++) {
            lane_entry(state, lane);
        }
    }

#ifdef VERIFS
    assert(state->arrivals == state->entries + state_queue_total(state) + state->lost +
                                  state->pending[0] + state->pending[1]);
    assert(state->entries + state->placed == state->exits + state_active_count(state));
#endif
    /* Pas de borne haute : Q_max peut baisser en direct, la file se vide ensuite. */
    assert(state->queue >= 0 && state->queue1 >= 0);

    state->t++;
    return state->entered_count > 0 ? state->entered[0] : -1;
}

/* Annule la dernière entrée non encore annulée (échec de fork). */
void entry_cancel(State *state, int slot) {
    assert(state != NULL);
    Vehicle *car = &state->vehicles[slot];
    if (state->params->giratoire) {
        gir_entry_cancel(state, slot);
        return;
    }
    int lane = car->x / state->params->road_length;
    assert(car->active && car->x % state->params->road_length == 0 && state->occ[car->x] == slot);
    assert(car->id == state->next_id - 1);

    if (car->cls == VEH_CLASS_AMBULANCE) {
        state->amb_arrivals--;
    }
    car->active = false;
    state->occ[car->x] = CELL_FREE;
    state->next_id--;
    if (car->injected) {
        state->pending[lane]++;
    } else if (lane == 0) {
        state->queue++;
    } else {
        state->queue1++;
    }
    state->entries--;
}

void sim_step(State *state) {
    assert(state != NULL);
    int n = params_cells(state->params);

    step_begin(state);

    for (int i = 0; i < n; i++) {
        if (state->vehicles[i].active) {
            vehicle_compute(state, i);
        }
    }

    step_arbitrate(state);

    for (int i = 0; i < n; i++) {
        if (!state->vehicles[i].active) {
            continue;
        }
        int moved = vehicle_move(state, i);
        if (moved == MOVE_EXITED) {
            state->exits++;
            const Vehicle *car = &state->vehicles[i];
            if (car->cls == VEH_CLASS_AMBULANCE) {
                state->amb_exits++;
                state->amb_time_sum += state->t + 1 - car->enter_t;
            }
        }
        if (moved != MOVE_ON_ROAD) {
            state->passages++;
        }
    }

    step_end(state);

    /* sim_proc confie ces propositions aux 2n processus de flux, avec le même résultat. */
    if (state->params->giratoire) {
        for (int f = 0; f < PED_FLOWS; f++) {
            ped_compute(state, f);
        }
        gir_controls(state);
    }
}
