/* Rôle : règles du giratoire à deux voies, avec piétons et ambulances.
 * Décisions : R21, R23 à R25, R50, R56, R60, R62, R64, R67, R68, R74 ; D13, D26, D27.
 * Invariants : un véhicule par cellule ; les trajets d'un même pas sont disjoints (donc ni
 *   collision ni traversée) ; arrivées = entrées + en file + perdues.
 */
#include "modele/giratoire.h"
#include "modele/alea.h"
#include "modele/pietons.h"
#include <assert.h>

enum { ROUTE_LEAVE = -1, ROUTE_STOP = -2 };

/* Vrai si l'entrant peut s'engager sous R24 : cellule d'entrée et les v_max précédentes libres
   sur la voie extérieure, à l'instant t. */
static bool window_free(const State *state, int branch) {
    for (int d = 0; d <= state->params->v_max; d++) {
        int pos = (gir_entry_pos(branch) - d + GIR_RING) % GIR_RING;
        if (state->occ[gir_ring_cell(0, pos)] != CELL_FREE) {
            return false;
        }
    }
    return true;
}

int gir_lane_count(const State *state, int lane) {
    int count = 0;
    for (int pos = 0; pos < GIR_RING; pos++) {
        count += state->occ[gir_ring_cell(lane, pos)] != CELL_FREE;
    }
    return count;
}

/* Cellule adjacente de même position sur l'autre voie (anneau ou branche), -1 sinon. */
static int gir_side_cell(const State *state, int x) {
    const Cell *cell = &state->graph.cells[x];
    if (cell->type == CELL_RING) {
        return cell->lane == 0 ? cell->left : cell->right;
    }
    if (cell->type == CELL_ENTRY) {
        int file = 2 * cell->branch + cell->lane;
        int pos = x - gir_entry_cell(file, 0);
        return gir_entry_cell(2 * cell->branch + (1 - cell->lane), pos);
    }
    if (cell->type == CELL_EXIT) {
        int file = 2 * cell->branch + cell->lane;
        int pos = x - gir_exit_cell(file, 0);
        return gir_exit_cell(2 * cell->branch + (1 - cell->lane), pos);
    }
    return -1;
}

/* Cellule d = 1, 2, ... cases derrière x le long de sa voie, -1 au-delà. */
static int gir_prev_cell(const State *state, int x, int d) {
    const Cell *cell = &state->graph.cells[x];
    if (cell->type == CELL_RING) {
        int lane = cell->lane;
        int pos = x % GIR_RING;
        return gir_ring_cell(lane, (pos - d + GIR_RING) % GIR_RING);
    }
    if (cell->type == CELL_ENTRY) {
        int file = 2 * cell->branch + cell->lane;
        int pos = x - gir_entry_cell(file, 0);
        return d <= pos ? gir_entry_cell(file, pos - d) : -1;
    }
    if (cell->type == CELL_EXIT) {
        int file = 2 * cell->branch + cell->lane;
        int pos = x - gir_exit_cell(file, 0);
        if (d <= pos) {
            return gir_exit_cell(file, pos - d);
        }
        int from_ring = d - pos - 1;
        int exit_pos = gir_exit_pos(cell->branch);
        return gir_ring_cell(0, (exit_pos - from_ring + GIR_RING) % GIR_RING);
    }
    (void)state;
    return -1;
}

/* Id de la première ambulance derrière x dans le voisinage de cession, 0 : aucune. */
static long gir_ambulance_behind(const State *state, int x) {
    int radius = YIELD_RADIUS(state->params->v_max);
    for (int d = 1; d <= radius; d++) {
        int prev = gir_prev_cell(state, x, d);
        if (prev < 0) {
            break;
        }
        int i = state->occ[prev];
        if (i != CELL_FREE && state->vehicles[i].active &&
            state->vehicles[i].cls == VEH_CLASS_AMBULANCE) {
            return state->vehicles[i].id;
        }
    }
    return 0;
}

/* R72 : rabattement devenu prioritaire, le véhicule ne repart plus pour un tour. */
static bool fold_due(const Params *params, const Vehicle *car) {
    return params->antifamine && car->missed >= INNER_LANE_LMAX;
}

/* Cellule suivante du trajet de car depuis c, d'après l'état à t. through : seconde cellule
   prise par le même déplacement (traversée de la voie extérieure), sinon -1. */
static int route_step(const State *state, const Vehicle *car, int c, int *through) {
    const Params *params = state->params;
    const Cell *cell = &state->graph.cells[c];
    *through = -1;

    if (cell->type == CELL_EXIT) {
        return cell->next < 0 ? ROUTE_LEAVE : cell->next;
    }
    if (cell->type == CELL_ENTRY) {
        if (state->graph.cells[cell->next].type == CELL_ENTRY) {
            return cell->next;
        }
        bool token = state->gate[gir_ring_cell(cell->lane, gir_entry_pos(cell->branch))] &
                     GATE_TOKEN;
        if (params->ring_priority && !token && !window_free(state, cell->branch)) {
            return ROUTE_STOP;
        }
        if (cell->lane == 1) {
            *through = gir_ring_cell(0, gir_entry_pos(cell->branch));
        }
        return cell->next;
    }
    if (c % GIR_RING == gir_exit_pos(car->dest)) {
        if (cell->lane == 0) {
            /* R25 : sortie occupée, attendre (le trajet bute sur elle) ou refaire un tour. */
            if (!params->exit_lap || state->occ[cell->alt_next] == CELL_FREE) {
                return cell->alt_next;
            }
        } else if (!params->fold_lap || fold_due(params, car)) {
            return ROUTE_STOP;   /* R68 : rabattement manqué, attendre devant la sortie */
        }
    }
    return cell->next;
}

/* Ajoute les contrôles du parent : passage fermé (R29), anneau retenu (R72). */
static int route_next(const State *state, const Vehicle *car, int c, int *through) {
    int next = route_step(state, car, c, through);
    if (next < 0) {
        return next;
    }
    const Cell *to = &state->graph.cells[next];
    if ((state->gate[next] & GATE_PED) ||
        (state->graph.cells[c].type == CELL_RING && to->type == CELL_RING &&
         (state->gate[next] & (GATE_TOKEN | GATE_LMAX)))) {
        return ROUTE_STOP;
    }
    return next;
}

/* [CODE CRITIQUE SE : Règle C3 au passage piéton — R46, R66]
 * Problème : un véhicule arrêté sur un passage le garde tant que sa suite est occupée ; une
 *   vague engagée l'attend, et ils peuvent s'attendre en cercle (détenir et attendre).
 * Mécanisme : un déplacement ne finit sur une moitié que si la cellule suivante est libre ;
 *   sinon la vitesse est réduite (elle ne fait que baisser).
 * Invariant garanti : aucun véhicule ne s'arrête sur un passage avec sa suite occupée.
 * Paramètre clé : CROSSWALK_DELTA (voir include/config.h)
 */
static int clamp_c3(const State *state, const Vehicle *car, int v) {
    while (state->params->rule_c3 && v > 0) {
        int c = car->x, through;
        for (int step = 0; step < v && c >= 0; step++) {
            c = route_next(state, car, c, &through);
        }
        if (c < 0) {
            return v;
        }
        const Cell *cell = &state->graph.cells[c];
        if (cell->type != CELL_ENTRY && cell->type != CELL_EXIT) {
            return v;
        }
        bool crosswalk = c == ped_cell(cell->branch, PED_SIDE_E, cell->lane) ||
                         c == ped_cell(cell->branch, PED_SIDE_S, cell->lane);
        if (!crosswalk || state->occ[cell->next] == CELL_FREE) {
            return v;
        }
        v--;
    }
    return v;
}

/* Écart le long du trajet depuis c, plafonné à v_max (D18). */
static int route_gap(const State *state, const Vehicle *car, int c) {
    int dist = 0;
    while (dist < state->params->v_max) {
        int through;
        int nxt = route_next(state, car, c, &through);
        if (nxt == ROUTE_LEAVE) {
            return state->params->v_max;
        }
        if (nxt == ROUTE_STOP || state->occ[nxt] != CELL_FREE ||
            (through >= 0 && state->occ[through] != CELL_FREE)) {
            break;
        }
        c = nxt;
        dist++;
    }
    return dist;
}

/* D6, D7, D27 : accélération, écart, puis aléa. */
static int limited_velocity(const Params *params, int v_prev, int g, double u) {
    int v = v_prev + 1;
    v = v > params->v_max ? params->v_max : v;
    v = v > g ? g : v;
    return u < params->p && v > 0 ? v - 1 : v;
}

/* R23, R68 : voie intérieure, dans le dernier tronçon avant sa sortie. */
static bool wants_outer(const State *state, const Vehicle *car) {
    const Cell *cell = &state->graph.cells[car->x];
    if (cell->type != CELL_RING || cell->lane != 1) {
        return false;
    }
    int left = (gir_exit_pos(car->dest) - car->x % GIR_RING + GIR_RING) % GIR_RING;
    return left < GIR_S;
}

void gir_compute(State *state, int i, double u) {
    Vehicle *car = &state->vehicles[i];
    const Params *params = state->params;
    int g = route_gap(state, car, car->x);
    int v = clamp_c3(state, car, limited_velocity(params, car->v, g, u));

    car->change = false;
    car->heir = false;
    car->yielding = false;
    car->amb_seen = 0;
    car->v_stay = v;
    state->vnew[i] = v;

    /* R50, R56 : un véhicule normal devant une ambulance tente de libérer sa case. */
    if (params->priority && car->cls != VEH_CLASS_AMBULANCE) {
        long amb = gir_ambulance_behind(state, car->x);
        if (amb != 0) {
            car->amb_seen = amb;
            int side = gir_side_cell(state, car->x);
            if (side >= 0 && state->occ[side] == CELL_FREE &&
                !(state->gate[side] & GATE_TOKEN)) {
                int g_side = route_gap(state, car, side);
                car->change = true;
                car->yielding = true;
                car->heir = true;
                state->vnew[i] = limited_velocity(params, car->v, g < g_side ? g : g_side, u);
                return;
            }
        }
    }

    if (!wants_outer(state, car)) {
        return;
    }
    int side = gir_side_cell(state, car->x);
    if (side < 0 || state->occ[side] != CELL_FREE || (state->gate[side] & GATE_TOKEN)) {
        return;
    }
    /* R53, R62 : v' = min(v + 1, v_max, g, g') ; g = 0 : décalage sur place. */
    int g_side = route_gap(state, car, side);
    car->change = true;
    state->vnew[i] = limited_velocity(params, car->v, g < g_side ? g : g_side, u);
}

/* Cellules que prend le véhicule i dans ce pas (hors sa cellule actuelle). */
static int path_cells(const State *state, int i, int *cells) {
    const Vehicle *car = &state->vehicles[i];
    int n = 0;
    int c = car->x;
    if (car->change) {
        c = gir_side_cell(state, c);
        cells[n++] = c;
    }
    for (int step = 0; step < state->vnew[i]; step++) {
        int through;
        c = route_next(state, car, c, &through);
        assert(c != ROUTE_STOP);
        if (c == ROUTE_LEAVE) {
            break;
        }
        if (through >= 0) {
            cells[n++] = through;
        }
        cells[n++] = c;
    }
    return n;
}

/* Par véhicule : le changement de voie, v_max pas, et la cellule traversée. */
#define PATH_MAX (V_MAX_LIMIT + 2)

/* [CODE CRITIQUE SE : Arbitrage des trajets au giratoire — D26, R24, R65, R68]
 * Problème : entrants, véhicules de l'anneau et véhicules qui se rabattent convergent ; des
 *   processus décidant seuls prendraient la même cellule ou se traverseraient.
 * Mécanisme : entre les deux barrières, le parent seul réserve chaque cellule de chaque trajet
 *   (conflit_arbitrer) ; un perdant renonce au rabattement, sinon s'arrête une case avant.
 *   Rang : au témoin, l'entrant l'emporte (priorité à droite) ; avec priorite_anneau,
 *   l'anneau l'emporte.
 * Invariant garanti : trajets disjoints, donc exclusion ; les vitesses ne font que baisser,
 *   donc terminaison ; résultat indépendant de l'ordre des processus (D28).
 * Paramètre clé : MAX_CELLS (voir include/config.h)
 */
/* Un perdant renonce au rabattement, sinon s'arrête une case avant. */
static void slow_down(State *state, int i) {
    Vehicle *car = &state->vehicles[i];
    if (car->change) {
        car->change = false;
        car->yielding = false;
        state->vnew[i] = car->v_stay;
    } else {
        assert(state->vnew[i] > 0);
        state->vnew[i] = clamp_c3(state, car, state->vnew[i] - 1);
    }
}

/* [CODE CRITIQUE SE : Compteur d'admission K <= N - 1 par voie d'anneau — R69, R70 (G2)]
 * Problème : une voie pleine (K = N) sans véhicule à sa sortie est un interblocage
 *   circulaire : chacun détient sa cellule et attend la suivante.
 * Mécanisme : après l'arbitrage, le parent compte les véhicules que chaque voie aurait à t+1 ;
 *   au-delà de N - 1, il refuse la dernière admission (entrée ou rabattement), à la manière
 *   d'un sémaphore à N - 1 jetons.
 * Invariant garanti : au moins une cellule libre par voie, donc le cycle 40/40 n'existe pas.
 * Paramètre clé : GIR_RING (voir include/config.h)
 */
static bool refuse_admission(State *state) {
    int count[2] = {0, 0};
    int refused[2] = {-1, -1};
    for (int i = 0; i < GIR_CELLS; i++) {
        const Vehicle *car = &state->vehicles[i];
        if (!car->active) {
            continue;
        }
        int path[PATH_MAX];
        int n = path_cells(state, i, path);
        int last = n > 0 ? path[n - 1] : car->x;
        const Cell *to = &state->graph.cells[last];
        if (to->type != CELL_RING) {
            continue;
        }
        count[to->lane]++;
        const Cell *from = &state->graph.cells[car->x];
        bool admission = from->type != CELL_RING || from->lane != to->lane;
        if (admission && (refused[to->lane] < 0 ||
                          car->id > state->vehicles[refused[to->lane]].id)) {
            refused[to->lane] = i;
        }
    }
    bool changed = false;
    for (int lane = 0; lane < 2; lane++) {
        if (count[lane] > GIR_RING - 1 && refused[lane] >= 0) {
            slow_down(state, refused[lane]);
            changed = true;
        }
    }
    return changed;
}

void gir_arbitrate(State *state) {
    static ConflitDemande claims[MAX_CELLS * PATH_MAX];
    static int owner[MAX_CELLS * PATH_MAX];
    static int winner[MAX_CELLS * PATH_MAX];
    bool lost[MAX_VEHICLES];

    for (;;) {
        int n = 0;
        for (int i = 0; i < GIR_CELLS; i++) {
            const Vehicle *car = &state->vehicles[i];
            lost[i] = false;
            if (!car->active) {
                continue;
            }
            const Cell *cell = &state->graph.cells[car->x];
            bool entering = cell->type == CELL_ENTRY;
            int rank = entering != state->params->ring_priority;
            int path[PATH_MAX];
            int count = path_cells(state, i, path);
            assert(count <= PATH_MAX);
            for (int k = 0; k < count; k++) {
                owner[n] = i;
                claims[n] = (ConflitDemande){car->id, path[k], rank * MAX_CELLS + car->x % GIR_RING,
                                             car->cls, car->heir};
                n++;
            }
        }
        if (conflit_arbitrer(claims, n, winner) == 0) {
            if ((state->params->guarantee || state->params->tolerant) && refuse_admission(state)) {
                continue;
            }
            return;
        }
        for (int k = 0; k < n; k++) {
            if (winner[k] != k) {
                lost[owner[k]] = true;
            }
        }
        for (int i = 0; i < GIR_CELLS; i++) {
            if (!lost[i]) {
                continue;
            }
            slow_down(state, i);
        }
    }
}

int gir_move(State *state, int i) {
    Vehicle *car = &state->vehicles[i];
    int c = car->x;
    if (car->change) {
        c = gir_side_cell(state, c);
        car->change = false;
    }
    car->v = state->vnew[i];
    for (int step = 0; step < car->v; step++) {
        int through;
        int nxt = route_next(state, car, c, &through);
        assert(nxt != ROUTE_STOP);
        const Cell *cell = &state->graph.cells[c];
        if (cell->type == CELL_RING && cell->lane == 1 && c % GIR_RING == gir_exit_pos(car->dest)) {
            car->missed++;
        }
        if (nxt == ROUTE_LEAVE) {
            car->active = false;
            return MOVE_EXITED;
        }
        c = nxt;
    }
    car->x = c;
    return MOVE_ON_ROAD;
}

/* R74, R21 : arrivée de Bernoulli par branche, destination uniforme sans demi-tour, tirées sur
   deux canaux sans état (D27). R23 : la destination choisit la file. */
static void arrival(State *state, int branch) {
    const Params *params = state->params;
    if (tirage(params->seed, GIR_ARRIVAL_DRAW_ID - (uint64_t)branch, (uint64_t)state->t) >=
        params->alpha) {
        return;
    }
    double u = tirage(params->seed, GIR_DEST_DRAW_ID - (uint64_t)branch, (uint64_t)state->t);
    int distance = 1 + (int)(u * (GIR_BRANCHES - 1));
    GirQueue *queue = &state->gq[2 * branch + (distance >= 2)];
    state->arrivals++;
    if (queue->count >= params->queue_max) {
        state->lost++;
        return;
    }
    queue->dest[(queue->head + queue->count) % GIR_QUEUE_MAX] =
        (uint8_t)((branch + distance) % GIR_BRANCHES);
    queue->count++;
}

/* Bit 7 de GirQueue.dest : véhicule déjà classé ambulance (injection ou entrée annulée). */
#define GIR_QUEUE_AMB 0x80

static void entry(State *state, int file) {
    const Params *params = state->params;
    GirQueue *queue = &state->gq[file];
    int x = gir_entry_cell(file, 0);
    if (queue->count == 0 || state->occ[x] != CELL_FREE) {
        return;
    }
    uint8_t packed = queue->dest[queue->head];
    int dest = packed & (GIR_QUEUE_AMB - 1);
    Vehicle probe = {.dest = dest};
    int g = route_gap(state, &probe, x);
    int i = state_activate(state, x, params->v_inj < g ? params->v_inj : g);
    Vehicle *car = &state->vehicles[i];
    car->dest = dest;
    if (packed & GIR_QUEUE_AMB) {
        car->cls = VEH_CLASS_AMBULANCE;
    } else if (tirage(params->seed, CLASS_DRAW_ID, (uint64_t)car->id) < params->gamma) {
        car->cls = VEH_CLASS_AMBULANCE;
    }
    if (car->cls == VEH_CLASS_AMBULANCE) {
        state->amb_arrivals++;
    }
    queue->head = (queue->head + 1) % GIR_QUEUE_MAX;
    queue->count--;
    state->entries++;
    state->entered[state->entered_count++] = i;
}

/* CMD_INJECT_AMB : ambulance à la prochaine cellule d'entrée libre du giratoire. */
static void inject_entry(State *state, int file) {
    Params *params = state->params;
    int x = gir_entry_cell(file, 0);
    if (params->pending_amb <= 0 || state->occ[x] != CELL_FREE) {
        return;
    }
    int branch = file / 2;
    int lane = file % 2;
    int dest = (branch + (lane ? 2 : 1)) % GIR_BRANCHES;
    Vehicle probe = {.dest = dest};
    int g = route_gap(state, &probe, x);
    int i = state_activate(state, x, params->v_inj < g ? params->v_inj : g);
    Vehicle *car = &state->vehicles[i];
    car->dest = dest;
    car->cls = VEH_CLASS_AMBULANCE;
    car->injected = true;
    params->pending_amb--;
    state->arrivals++;
    state->entries++;
    state->amb_arrivals++;
    state->entered[state->entered_count++] = i;
}

void gir_step_end(State *state) {
    for (int branch = 0; branch < GIR_BRANCHES; branch++) {
        arrival(state, branch);
    }
    for (int file = 0; file < GIR_FILES; file++) {
        inject_entry(state, file);
    }
    for (int file = 0; file < GIR_FILES; file++) {
        entry(state, file);
    }
}

void gir_entry_cancel(State *state, int slot) {
    Vehicle *car = &state->vehicles[slot];
    int file = (car->x - gir_entry_cell(0, 0)) / BRANCH_LEN_IN;
    assert(car->active && car->x == gir_entry_cell(file, 0) && state->occ[car->x] == slot);
    assert(car->id == state->next_id - 1);

    GirQueue *queue = &state->gq[file];
    queue->head = (queue->head + GIR_QUEUE_MAX - 1) % GIR_QUEUE_MAX;
    queue->dest[queue->head] = (uint8_t)(car->dest |
                                         (car->cls == VEH_CLASS_AMBULANCE ? GIR_QUEUE_AMB : 0));
    queue->count++;
    if (car->cls == VEH_CLASS_AMBULANCE) {
        state->amb_arrivals--;
    }
    car->active = false;
    state->occ[car->x] = CELL_FREE;
    state->next_id--;
    state->entries--;
}
