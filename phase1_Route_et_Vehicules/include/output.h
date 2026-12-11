#ifndef OUTPUT_H
#define OUTPUT_H

#include "sim.h"
#include <stdio.h>

/* Fichiers de sortie de la tâche 2 (§7) : trace.csv et compteurs.csv. */
typedef struct {
    FILE *trace;
    FILE *counters;
} Output;

/* Ouvre les deux fichiers dans dir et écrit l'en-tête (paramètres, graine, colonnes).
   Renvoie 0, ou −1 après un message perror. */
int output_open(Output *out, const char *dir, const Params *params);
/* Écrit l'état à t : une ligne par véhicule actif (ids croissants), une ligne de compteurs. */
void output_write(Output *out, const State *state);
/* Ferme les fichiers. Renvoie 0, ou −1 si une écriture a échoué. */
int output_close(Output *out);

#endif /* OUTPUT_H */
