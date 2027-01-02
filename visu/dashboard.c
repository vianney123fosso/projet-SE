/* Rôle : mesures glissantes et demandes de réglage du tableau de bord.
 * Décisions : D33, D35, R65.
 * Invariants : sans raylib ; les bornes sont celles de cmd_apply.
 */
#include "dashboard.h"
#include <math.h>
#include <stdio.h>

void metrics_at(const Source *source, long index, Metrics *out) {
    assert(source != NULL && out != NULL);
    const Observation *obs = source_peek(source, index);
    long from = source_window_start(source, index, RATE_WINDOW);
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
    case CMD_SET_GAMMA:
    case CMD_SET_PRIO_AMB:
    case CMD_INJECT_AMB: return !topo->ring && (gir || topo->lanes == 2);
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

void controls_set(Controls *controls, Source *source, int type, double value) {
    if (!source_send(source, type, value)) {
        return;
    }
    controls->pending[type] = true;
    controls->wanted[type] = value;
    /* Comme cmd_apply : activer G1 strict coupe la tolérante, et inversement. */
    if (value >= 0.5 && (type == CMD_SET_GARANTIE || type == CMD_SET_TOLERANTE)) {
        int other = type == CMD_SET_GARANTIE ? CMD_SET_TOLERANTE : CMD_SET_GARANTIE;
        controls->pending[other] = true;
        controls->wanted[other] = 0.0;
    }
}

void controls_change(Controls *controls, Source *source, const Observation *latest, int type,
                     int direction) {
    double value = controls_next(&source->topo, type, controls_value(controls, latest, type),
                                 direction);
    controls_set(controls, source, type, value);
}

/* ---------- Scénarios ---------- */

static const int PRESET_TYPES[] = {
    CMD_SET_ALPHA, CMD_SET_P, CMD_SET_BETA, CMD_SET_QMAX, CMD_SET_RING_PRIORITY,
    CMD_SET_EXIT_LAP, CMD_SET_FOLD_LAP, CMD_SET_GARANTIE, CMD_SET_TOLERANTE,
    CMD_SET_ANTIFAMINE, CMD_SET_REGLE_C3,
};
#define PRESET_SETTINGS ((int)(sizeof PRESET_TYPES / sizeof *PRESET_TYPES))

/* Valeurs données par Vianney le 31/12, dans l'ordre de PRESET_TYPES. */
static const double PRESETS[PRESET_COUNT][PRESET_SETTINGS] = {
    {0.70, 0.00, 0.15, 10, 1, 1, 1, 1, 0, 1, 0},   /* fluide (G1 + G2 + anti-famine) */
    {0.80, 0.15, 0.30, 10, 1, 0, 0, 0, 0, 0, 0},   /* saturation, famine */
    {0.70, 0.20, 0.00, 10, 0, 0, 0, 0, 0, 0, 0},   /* interblocage (témoin) */
};

void preset_apply(Controls *controls, Source *source, int preset) {
    assert(preset >= 0 && preset < PRESET_COUNT);
    for (int k = 0; k < PRESET_SETTINGS; k++) {
        controls_set(controls, source, PRESET_TYPES[k], PRESETS[preset][k]);
    }
    source_send(source, CMD_RESET, 0);
}

int preset_match(Controls *controls, const Observation *latest) {
    for (int preset = 0; preset < PRESET_COUNT; preset++) {
        int k = 0;
        while (k < PRESET_SETTINGS &&
               fabs(controls_value(controls, latest, PRESET_TYPES[k]) - PRESETS[preset][k]) < 1e-9) {
            k++;
        }
        if (k == PRESET_SETTINGS) {
            return preset;
        }
    }
    return -1;
}

/* ---------- Phrase d'état ---------- */

static const char *const BRANCH_NAMES[] = {"Est", "Nord", "Ouest", "Sud"};

/* « l’entrée Est » ou « les entrées Est, Nord et Sud » ; mask : une branche par bit. */
static void places(char *text, size_t size, unsigned mask, const char *one, const char *many) {
    int count = 0;
    for (int b = 0; b < GIR_BRANCHES; b++) {
        count += (mask >> b) & 1;
    }
    size_t used = (size_t)snprintf(text, size, "%s", count > 1 ? many : one);
    for (int b = 0, seen = 0; b < GIR_BRANCHES && used < size; b++) {
        if ((mask >> b) & 1) {
            seen++;
            used += (size_t)snprintf(text + used, size - used, "%s%s",
                                     seen == 1 ? " " : seen == count ? " et " : ", ",
                                     BRANCH_NAMES[b]);
        }
    }
}

void dashboard_phrase(const ObsTopology *topo, const Observation *obs, char *text, size_t size) {
    assert(topo != NULL && obs != NULL && text != NULL);
    unsigned deadlock = 0, famine_entry = 0, famine_exit = 0, famine_lane = 0, slow_entry = 0;
    int famine = 0, slow = 0, ambulance = -1;
    for (int k = 0; k < obs->count; k++) {
        const ObsVehicle *car = &obs->vehicles[k];
        const ObsCell *cell = &topo->cells[car->cell];
        VehState state = obs_veh_state(car);
        if (car->flags & OBS_VEH_AMBULANCE) {
            ambulance = car->cell % (topo->cell_count / topo->lanes);
        }
        slow += state != VEH_ST_FLUID;
        famine += state == VEH_ST_FAMINE;
        if (state == VEH_ST_DEADLOCK) {
            deadlock |= 1u << cell->lane;
        } else if (state == VEH_ST_FAMINE && topo->branches > 0) {
            if (cell->kind == CELL_ENTRY) {
                famine_entry |= 1u << cell->branch;
            } else if (cell->kind == CELL_EXIT) {
                famine_exit |= 1u << cell->branch;
            } else {
                famine_lane |= 1u << cell->lane;
            }
        } else if (state == VEH_ST_SLOW && cell->kind == CELL_ENTRY) {
            slow_entry |= 1u << cell->branch;
        }
    }
    char where[96];
    if (deadlock != 0) {
        snprintf(text, size, "Interblocage sur %s (40 / 40)",
                 deadlock == 3 ? "les deux voies" : deadlock == 2 ? "la voie intérieure"
                                                                  : "la voie extérieure");
    } else if (famine_entry != 0) {
        places(where, sizeof where, famine_entry, "l’entrée", "les entrées");
        snprintf(text, size, "Famine sur %s", where);
    } else if (famine_lane != 0) {
        snprintf(text, size, "Famine sur %s",
                 famine_lane == 3 ? "les deux voies de l’anneau"
                 : famine_lane == 2 ? "la voie intérieure" : "la voie extérieure");
    } else if (famine_exit != 0) {
        places(where, sizeof where, famine_exit, "la sortie", "les sorties");
        snprintf(text, size, "Famine sur %s", where);
    } else if (famine > 0) {
        snprintf(text, size, "Famine : %d véhicule%s à l’arrêt", famine, famine > 1 ? "s" : "");
    } else if (ambulance >= 0) {
        snprintf(text, size, "Ambulance à la case %d", ambulance);
    } else if (obs->count >= 8 && 2 * slow > obs->count) {
        if (slow_entry != 0) {
            places(where, sizeof where, slow_entry, "l’entrée", "les entrées");
            snprintf(text, size, "Trafic ralenti sur %s", where);
        } else {
            snprintf(text, size, "Le trafic est ralenti");
        }
    } else {
        snprintf(text, size, "Le trafic est fluide");
    }
}
