/* Rôle : règles du giratoire à deux voies (trajet, voie, entrée, sortie, arbitrage).
 * Décisions : R21, R23 à R25, R60, R62, R67, R68, R74 ; D26, D27.
 * Invariants : un véhicule par cellule ; les trajets d'un même pas sont disjoints.
 */
#ifndef MODELE_GIRATOIRE_H
#define MODELE_GIRATOIRE_H

#include "sim.h"

/* Cellules du graphe : voie extérieure, voie intérieure, puis les files (2 * branche + voie). */
static inline int gir_ring_cell(int lane, int pos) { return lane * GIR_RING + pos; }
static inline int gir_entry_cell(int file, int i) { return 2 * GIR_RING + file * BRANCH_LEN_IN + i; }
static inline int gir_exit_cell(int file, int i) {
    return 2 * GIR_RING + GIR_FILES * BRANCH_LEN_IN + file * BRANCH_LEN_OUT + i;
}
/* Position de sortie et d'entrée d'une branche : la sortie juste avant l'entrée (R22). */
static inline int gir_exit_pos(int branch) { return branch * GIR_S; }
static inline int gir_entry_pos(int branch) { return branch * GIR_S + 1; }

/* Véhicules sur la voie lane de l'anneau. */
int gir_lane_count(const State *state, int lane);

void gir_compute(State *state, int i, double u);
void gir_arbitrate(State *state);
int gir_move(State *state, int i);
void gir_step_end(State *state);
void gir_entry_cancel(State *state, int slot);

#endif /* MODELE_GIRATOIRE_H */
