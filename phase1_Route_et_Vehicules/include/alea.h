#ifndef ALEA_H
#define ALEA_H

#include <stdint.h>

/* D27 : tirage dans [0, 1), fonction pure de (graine, id, t). id 0 : arrivée ; id ≥ 1 : véhicules. */
double tirage(uint64_t seed, uint64_t id, uint64_t t);

#endif /* ALEA_H */
