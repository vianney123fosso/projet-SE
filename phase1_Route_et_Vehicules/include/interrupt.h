#ifndef INTERRUPT_H
#define INTERRUPT_H

#include <signal.h>

/* Nombre de SIGINT reçus (D37). Non nul : finir le pas en cours, puis terminer. */
extern volatile sig_atomic_t interrupt_count;

/* Non nul pendant l'attente de la fermeture de l'affichage : processus auquel le gestionnaire
   envoie SIGTERM à chaque SIGINT (spec de la tâche 5, P1). */
extern volatile sig_atomic_t interrupt_term_pid;

/* Installe le gestionnaire de SIGINT, avant tout fork (R2). Renvoie 0, ou −1 après un message
   perror. */
int interrupt_install(void);

#endif /* INTERRUPT_H */
