/* Rôle : gestion propre de SIGINT pour le parent, les véhicules et l'affichage.
 * Décisions : D37, R1, R2.
 * Invariants : pas de SA_RESTART, gestionnaire async-signal-safe uniquement.
 * Fonctions clés : interrupt_install.
 */
#ifndef SE_INTERRUPT_H
#define SE_INTERRUPT_H

#include <signal.h>

/* Nombre de SIGINT reçus (D37). Non nul : finir le pas en cours, puis terminer. */
extern volatile sig_atomic_t interrupt_count;

/* Non nul pendant l'attente de la fermeture de l'affichage : processus auquel le gestionnaire
   envoie SIGTERM à chaque SIGINT (P1). */
extern volatile sig_atomic_t interrupt_term_pid;

/* Installe le gestionnaire de SIGINT, avant tout fork (R2). Renvoie 0, ou -1 après perror. */
int interrupt_install(void);

#endif /* SE_INTERRUPT_H */
