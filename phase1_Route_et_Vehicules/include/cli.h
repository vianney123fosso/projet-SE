#ifndef CLI_H
#define CLI_H

#include "sim.h"

/* Lit les options du §4 de la tâche 2 (et -o dossier). Valeur invalide : message et fin avec
   le code 1 ; -h : aide et fin avec le code 0. */
void cli_parse(int argc, char **argv, Params *params, const char **dir);

#endif /* CLI_H */
