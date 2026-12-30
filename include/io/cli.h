/* Rôle : analyse de la ligne de commande et validation des options (-o, -r, -g, etc.).
 * Décisions : D29, D33, D35.
 * Invariants : valeur invalide -> message et exit(1) ; -h -> aide et exit(0).
 * Fonctions clés : cli_parse.
 */
#ifndef IO_CLI_H
#define IO_CLI_H

#include "../modele/sim.h"

/* Options qui ne sont pas des paramètres du modèle. */
typedef struct {
    const char *dir;       /* -o : dossier des fichiers CSV */
    const char *record;    /* -r : fichier .obs, ou NULL (D35) */
    const char *consumer;  /* -g : programme d'affichage, ou NULL (D33) */
    bool full_trace;       /* --trace : CSV complets même avec -T 0 et -g */
} Options;

void cli_parse(int argc, char **argv, Params *params, Options *options);

#endif /* IO_CLI_H */
