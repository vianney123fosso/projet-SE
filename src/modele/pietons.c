/* Rôle : vagues piétonnes, puis contrôles (passages, jeton d'entrée, priorité ell_max).
 * Décisions : R29, R61, R65, R70 (G1), R71 (epsilon, H), R72 (M_p, M_e, ell_max) ; D27.
 * Invariants : une vague n'entre que sur une moitié sans véhicule ; le parent seul écrit
 *   flux et contrôles.
 */
#include "modele/pietons.h"
#include "modele/alea.h"
#include "modele/giratoire.h"
#include <math.h>

bool ped_on_half(const State *state, int branch, int side) {
    for (int f = 2 * branch; f < 2 * branch + 2; f++) {
        const PedFlow *flow = &state->ped[f];
        if (flow->half != 0 && ped_side(f, flow->half) == side) {
            return true;
        }
    }
    return false;
}

static bool half_free(const State *state, int branch, int side) {
    return state->occ[ped_cell(branch, side, 0)] == CELL_FREE &&
           state->occ[ped_cell(branch, side, 1)] == CELL_FREE;
}

/* R71 : risque que la moitié E reste occupée. 1 si un véhicule y est bloqué ; sinon p^H
   (il devrait ralentir H fois de suite) ; 0 si la moitié est libre. */
static double half_risk(const State *state, int branch) {
    double risk = 0.0;
    for (int lane = 0; lane < 2; lane++) {
        int c = ped_cell(branch, PED_SIDE_E, lane);
        if (state->occ[c] == CELL_FREE) {
            continue;
        }
        if (state->occ[state->graph.cells[c].next] != CELL_FREE) {
            return 1.0;
        }
        risk = pow(state->params->p, state->params->tol_horizon);
    }
    return risk;
}

/* R29 : engagement sur la première moitié libre. R70 G1 : sans refuge, pas de vague de S vers E
   sans moitié E libre ; R71 : la version tolérante l'admet si le risque est au plus epsilon. */
static bool may_engage(const State *state, int f) {
    const Params *params = state->params;
    int branch = ped_branch(f);
    if (!half_free(state, branch, ped_side(f, 1))) {
        return false;
    }
    if (f % 2 != 0 || (!params->guarantee && !params->tolerant)) {
        return true;
    }
    return params->tolerant ? half_risk(state, branch) <= params->tol_eps
                            : half_free(state, branch, PED_SIDE_E);
}

void ped_compute(State *state, int f) {
    const PedFlow *flow = &state->ped[f];
    PedIntent intent = {0, 0};
    intent.arrive = tirage(state->params->seed, PED_ARRIVAL_DRAW_ID - (uint64_t)f,
                           (uint64_t)state->t) < state->params->beta;
    if (flow->half == 0) {
        intent.go = flow->pause == 0 && (flow->queue > 0 || intent.arrive) && may_engage(state, f);
    } else if (flow->half == 1) {
        intent.go = flow->timer <= 1 && half_free(state, ped_branch(f), ped_side(f, 2));
    }
    state->ped_intent[f] = intent;
}

static void ped_commit(State *state, int f) {
    const Params *params = state->params;
    PedFlow *flow = &state->ped[f];
    PedIntent intent = state->ped_intent[f];

    if (intent.arrive) {
        state->ped_arrivals++;
        if (flow->queue < params->q_p) {
            flow->queue++;
        } else {
            state->ped_lost++;
        }
    }
    if (flow->half == 0) {
        if (flow->pause > 0) {
            flow->pause--;
        } else if (intent.go && flow->queue > 0) {
            int wave = flow->queue;
            /* R72 : au plus M_p piétons servis d'affilée. */
            if (params->antifamine && wave > PED_QUOTA_MP - flow->served) {
                wave = PED_QUOTA_MP - flow->served;
            }
            flow->queue -= wave;
            flow->wave = wave;
            flow->half = 1;
            flow->timer = params->tau_p;
            flow->stuck = 0;
        } else if (flow->queue == 0) {
            flow->served = 0;
        }
    } else if (flow->half == 1) {
        if (flow->timer > 0) {
            flow->timer--;
        }
        if (flow->timer > 0) {
            return;
        }
        if (intent.go) {
            flow->half = 2;
            flow->timer = params->tau_p;
            flow->stuck = 0;
        } else if (++flow->stuck >= params->tol_horizon && params->tolerant) {
            /* Reprise de la version tolérante : la vague bloquée revient au trottoir. */
            flow->queue += flow->wave;
            flow->wave = 0;
            flow->half = 0;
            flow->stuck = 0;
            flow->pause = params->tau_p;
        }
    } else if (--flow->timer <= 0) {
        state->ped_crossed += flow->wave;
        flow->served += flow->wave;
        flow->wave = 0;
        flow->half = 0;
        if (flow->served >= PED_QUOTA_MP) {
            flow->served = 0;
            flow->pause = params->antifamine ? params->tau_p : 0;
        }
    }
}

/* Passages fermés : moitié occupée, ou seconde moitié réservée par une vague engagée
   (au bout de la première ; dès l'engagement de S vers E sous G1). */
static void gate_crosswalks(State *state) {
    const Params *params = state->params;
    for (int f = 0; f < PED_FLOWS; f++) {
        const PedFlow *flow = &state->ped[f];
        if (flow->half == 0) {
            continue;
        }
        int branch = ped_branch(f);
        bool reserve = flow->half == 1 &&
                       (flow->timer == 0 ||
                        (f % 2 == 0 && (params->guarantee || params->tolerant)));
        for (int lane = 0; lane < 2; lane++) {
            state->gate[ped_cell(branch, ped_side(f, flow->half), lane)] |= GATE_PED;
            if (reserve) {
                state->gate[ped_cell(branch, ped_side(f, 2), lane)] |= GATE_PED;
            }
        }
    }
}

/* R72 : jeton d'entrée. Un véhicule arrêté M_e pas à la ligne retient l'anneau devant lui
   (événement contrôlé C4). Suspendu si la voie visée n'a plus deux places : sinon la retenue
   et G2 s'attendraient mutuellement. */
static void gate_entries(State *state) {
    for (int file = 0; file < GIR_FILES; file++) {
        int i = state->occ[gir_entry_cell(file, BRANCH_LEN_IN - 1)];
        bool waiting = i != CELL_FREE && state->vehicles[i].v == 0;
        state->entry_wait[file] = waiting ? state->entry_wait[file] + 1 : 0;
        if (!state->params->antifamine || state->entry_wait[file] < ENTRY_TOKEN_ME ||
            gir_lane_count(state, file % 2) >= GIR_RING - 1) {
            continue;
        }
        int pos = gir_entry_pos(file / 2);
        for (int lane = 0; lane <= file % 2; lane++) {
            state->gate[gir_ring_cell(lane, pos)] |= GATE_TOKEN;
        }
    }
}

/* R72 : après ell_max rabattements manqués, la cellule voisine de la voie extérieure est
   retenue pour ce véhicule. */
static void gate_folds(State *state) {
    for (int pos = 0; pos < GIR_RING; pos++) {
        int i = state->occ[gir_ring_cell(1, pos)];
        if (i == CELL_FREE || pos != gir_exit_pos(state->vehicles[i].dest)) {
            continue;
        }
        Vehicle *car = &state->vehicles[i];
        if (car->v == 0) {
            car->missed++;
        }
        if (state->params->antifamine && car->missed >= INNER_LANE_LMAX &&
            gir_lane_count(state, 0) < GIR_RING - 1) {
            state->gate[gir_ring_cell(0, pos)] |= GATE_LMAX;
        }
    }
}

/* [CODE CRITIQUE SE : Contrôles posés par le parent seul — R65, R70 à R72]
 * Problème : piétons et véhicules se partagent les passages ; des décisions prises par les
 *   processus eux-mêmes donneraient des courses (piéton et véhicule sur la même cellule) et
 *   des famines.
 * Mécanisme : chaque flux n'écrit que sa proposition ; le parent, pendant que tous les
 *   processus attendent leur sémaphore, valide les flux puis repose le tableau gate[] que
 *   les véhicules lisent au pas suivant.
 * Invariant garanti : gate[] est constant pendant un pas ; aucune collision véhicule/piéton
 *   (R29) ; résultat indépendant de l'ordre des processus (D28).
 * Paramètre clé : PED_QUOTA_MP, ENTRY_TOKEN_ME, INNER_LANE_LMAX (voir include/config.h)
 */
void gir_controls(State *state) {
    for (int f = 0; f < PED_FLOWS; f++) {
        ped_commit(state, f);
    }
    for (int c = 0; c < GIR_CELLS; c++) {
        state->gate[c] = 0;
    }
    gate_crosswalks(state);
    gate_entries(state);
    gate_folds(state);
}
