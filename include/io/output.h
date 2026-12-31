/* Rôle : écriture des fichiers CSV de sortie (trace.csv et compteurs.csv).
 * Décisions : D28, R27, B16 (O_CLOEXEC).
 * Invariants : tri par id croissant dans trace.csv, en-tête avec paramètres et graine.
 * Fonctions clés : output_open, output_write, output_close.
 */
#ifndef IO_OUTPUT_H
#define IO_OUTPUT_H

#include "../modele/sim.h"
#include <stdio.h>

typedef struct {
    FILE *trace;
    FILE *counters;
    bool summary;    /* -T 0 avec -g : seule la ligne finale des compteurs est écrite */
} Output;

int output_open(Output *out, const char *dir, const Params *params);
void output_write(Output *out, const State *state);
/* Réinitialisation (tâche 12) : marque la coupure dans les deux fichiers ; t repart de 0. */
void output_reset(Output *out, const State *state);
/* En mode résumé, écrit la ligne finale ; sinon sans effet. */
void output_finish(Output *out, const State *state);
int output_close(Output *out);

#endif /* IO_OUTPUT_H */
