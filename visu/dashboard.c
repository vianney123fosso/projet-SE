/* Rôle : mesures glissantes et demandes de réglage du tableau de bord.
 * Décisions : D33, D35, R65.
 * Invariants : sans raylib ; les bornes sont celles de cmd_apply.
 */
#include "dashboard.h"
#include <math.h>

void metrics_at(const Source *source, long index, Metrics *out) {
    assert(source != NULL && out != NULL);
    const Observation *obs = source_peek(source, index);
    long from = index - RATE_WINDOW > source->first ? index - RATE_WINDOW : source->first;
    const Observation *old = source_peek(source, from);

    *out = (Metrics){.queue = obs->queue, .lost = (long)obs->lost};
    if (obs->t > old->t) {
        out->exit_rate = (double)(obs->exits - old->exits) / (double)(obs->t - old->t);
    }
    if (obs->arrivals > 0) {
        out->loss_ratio = (double)obs->lost / (double)obs->arrivals;
    }
    const ObsTopology *topo = &source->topo;
    bool ring_only = topo->branches > 0;
    int cells = topo->cell_count, occupied = 0;
    if (ring_only) {
        cells = 0;
        for (int c = 0; c < topo->cell_count; c++) {
            cells += topo->cells[c].kind == CELL_RING;
        }
    }
    long speed = 0;
    for (int k = 0; k < obs->count; k++) {
        const ObsVehicle *car = &obs->vehicles[k];
        speed += car->v;
        out->stopped += car->v == 0;
        occupied += !ring_only || topo->cells[car->cell].kind == CELL_RING;
    }
    out->occupancy = cells > 0 ? (double)occupied / cells : 0.0;
    if (ring_only && cells > 0) {
        out->occ_int = 2.0 * obs->ring_int / cells;
        out->occ_ext = 2.0 * obs->ring_ext / cells;
    }
    out->speed = obs->count > 0 ? (double)speed / obs->count : 0.0;
}

static double observed(const Observation *obs, int type) {
    switch (type) {
    case CMD_SET_ALPHA: return obs->alpha;
    case CMD_SET_P: return obs->p;
    case CMD_SET_GAMMA: return obs->gamma;
    case CMD_SET_QMAX: return obs->queue_max;
    case CMD_SET_RING_PRIORITY: return (obs->switches & OBS_SW_RING_PRIORITY) != 0;
    case CMD_SET_EXIT_LAP: return (obs->switches & OBS_SW_EXIT_LAP) != 0;
    case CMD_SET_FOLD_LAP: return (obs->switches & OBS_SW_FOLD_LAP) != 0;
    case CMD_SET_BETA: return obs->beta;
    case CMD_SET_GARANTIE: return (obs->switches & OBS_SW_GUARANTEE) != 0;
    case CMD_SET_TOLERANTE: return (obs->switches & OBS_SW_TOLERANT) != 0;
    case CMD_SET_ANTIFAMINE: return (obs->switches & OBS_SW_ANTIFAMINE) != 0;
    case CMD_SET_REGLE_C3: return (obs->switches & OBS_SW_C3) != 0;
    default: return 0.0;
    }
}

double controls_value(Controls *controls, const Observation *latest, int type) {
    assert(controls != NULL && latest != NULL && type > 0 && type < CMD_COUNT);
    double seen = observed(latest, type);
    if (controls->pending[type] && fabs(seen - controls->wanted[type]) < 1e-9) {
        controls->pending[type] = false;
    }
    return controls->pending[type] ? controls->wanted[type] : seen;
}

bool controls_available(const ObsTopology *topo, int type) {
    bool gir = topo->branches > 0;
    switch (type) {
    case CMD_SET_P: return true;
    case CMD_SET_ALPHA:
    case CMD_SET_QMAX: return !topo->ring;
    case CMD_SET_GAMMA: return !topo->ring && !gir && topo->lanes == 2;
    case CMD_SET_RING_PRIORITY:
    case CMD_SET_EXIT_LAP:
    case CMD_SET_FOLD_LAP:
    case CMD_SET_BETA:
    case CMD_SET_GARANTIE:
    case CMD_SET_TOLERANTE:
    case CMD_SET_ANTIFAMINE:
    case CMD_SET_REGLE_C3: return gir;
    default: return false;
    }
}

double controls_next(const ObsTopology *topo, int type, double value, int direction) {
    double step, max = 1.0;
    switch (type) {
    case CMD_SET_ALPHA:
    case CMD_SET_BETA:
    case CMD_SET_P: step = 0.05; break;
    case CMD_SET_GAMMA: step = 0.01; break;
    case CMD_SET_QMAX: step = 1.0; max = topo->branches > 0 ? GIR_QUEUE_MAX : CMD_QMAX_MAX; break;
    default: return value < 0.5;
    }
    /* Arrondi au centième : la valeur relue dans l'observation est exactement celle envoyée. */
    double next = round((value + (direction < 0 ? -step : step)) * 100.0) / 100.0;
    return next < 0.0 ? 0.0 : next > max ? max : next;
}

void controls_change(Controls *controls, Source *source, const Observation *latest, int type,
                     int direction) {
    double value = controls_next(&source->topo, type, controls_value(controls, latest, type),
                                 direction);
    if (source_send(source, type, value)) {
        controls->pending[type] = true;
        controls->wanted[type] = value;
    }
}
