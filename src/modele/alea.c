/* Rôle : tirage pseudo-aléatoire sans état (splitmix64).
 * Décisions : D27, D28.
 * Invariants : fonction pure de (seed, id, t) dans [0, 1).
 * Fonctions clés : tirage.
 */
#include "modele/alea.h"

/* Finaliseur de splitmix64 (D27). Arithmétique modulo 2^64. Source : RISQUES.md, R16. */
static uint64_t melange(uint64_t z) {
    z += 0x9E3779B97F4A7C15ULL;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

/* Définition exacte de D27. Les 53 bits de poids fort donnent un double dans [0, 1). */
double tirage(uint64_t seed, uint64_t id, uint64_t t) {
    uint64_t z = seed ^ (id * 0xD1B54A32D192ED03ULL) ^ (t * 0x8CB92BA72F3D8DD7ULL);
    return (double)(melange(z) >> 11) * 0x1.0p-53;
}
