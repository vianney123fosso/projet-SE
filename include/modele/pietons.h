/* Rôle : flux piétons (2n) et contrôles que le parent pose sur les cellules du giratoire.
 * Décisions : R20, R29, R46/R66, R61, R65, R70 à R72.
 * Invariants : aucun véhicule sur une moitié occupée ; arrivés = en file + engagés + traversés
 *   + perdus.
 */
#ifndef MODELE_PIETONS_H
#define MODELE_PIETONS_H

#include "sim.h"

/* Moitiés d'un passage : côté entrée (E) et côté sortie (S) de la branche. */
enum { PED_SIDE_E, PED_SIDE_S };

/* Flux f : branche f / 2 ; sens f % 2 : 0 traverse de S vers E, 1 de E vers S. */
static inline int ped_branch(int f) { return f / 2; }
static inline int ped_side(int f, int half) {
    return (f % 2 == 0) == (half == 1) ? PED_SIDE_S : PED_SIDE_E;
}
/* Cellule de la voie lane de la moitié side : P_k = {(E, L_e - 1 - delta), (S, delta)} (R20). */
static inline int ped_cell(int branch, int side, int lane) {
    int file = 2 * branch + lane;
    return side == PED_SIDE_E
               ? 2 * GIR_RING + file * BRANCH_LEN_IN + BRANCH_LEN_IN - 1 - CROSSWALK_DELTA
               : 2 * GIR_RING + GIR_FILES * BRANCH_LEN_IN + file * BRANCH_LEN_OUT + CROSSWALK_DELTA;
}

/* Vrai si des piétons sont sur la moitié side de la branche (réservation non comprise). */
bool ped_on_half(const State *state, int branch, int side);

/* Proposition du flux f d'après l'état : n'écrit que state->ped_intent[f] (processus de flux). */
void ped_compute(State *state, int f);

/* Fin de pas, parent seul : valide les flux puis repose tous les contrôles (state->gate). */
void gir_controls(State *state);

#endif /* MODELE_PIETONS_H */
