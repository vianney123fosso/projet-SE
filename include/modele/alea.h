/* Rôle : tirage pseudo-aléatoire sans état pour la reproductibilité (sim == sim_proc).
 * Décisions : D27, D28.
 * Invariants : fonction pure de (seed, id, t) dans [0, 1).
 * Fonctions clés : tirage.
 */
#ifndef MODELE_ALEA_H
#define MODELE_ALEA_H

#include <stdint.h>

/* D27 : tirage dans [0, 1), fonction pure de (graine, id, t). id 0 : arrivée ; id >= 1 : véhicules. */
double tirage(uint64_t seed, uint64_t id, uint64_t t);

#endif /* MODELE_ALEA_H */
