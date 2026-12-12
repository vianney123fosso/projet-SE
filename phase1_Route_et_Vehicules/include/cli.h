#ifndef CLI_H
#define CLI_H

#include "sim.h"

/* Options qui ne sont pas des paramètres du modèle. */
typedef struct {
    const char *dir;       /* -o : dossier des fichiers CSV */
    const char *record;    /* -r : fichier .obs, ou NULL (D35) */
    const char *consumer;  /* -g : programme d'affichage, ou NULL (D33) */
} Options;

/* Lit les options du §4 de la tâche 2, -o, -r et -g. Valeur invalide : message et fin avec le
   code 1 ; -h : aide et fin avec le code 0. */
void cli_parse(int argc, char **argv, Params *params, Options *options);

#endif /* CLI_H */
