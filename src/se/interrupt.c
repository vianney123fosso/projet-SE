/* Rôle : installation et gestionnaire du signal SIGINT pour arrêt propre.
 * Décisions : D37, R1, R2.
 * Invariants : aucune fonction non async-signal-safe dans le gestionnaire, SA_RESTART absent.
 * Fonctions clés : on_sigint, interrupt_install.
 */
#define _POSIX_C_SOURCE 200809L /* sigaction avec -std=c11 */

#include "se/interrupt.h"
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

volatile sig_atomic_t interrupt_count = 0;
volatile sig_atomic_t interrupt_term_pid = 0;

/* [CODE CRITIQUE SE : Gestionnaire SIGINT async-signal-safe sans SA_RESTART — D37, R1]
 * Problème : interrompre proprement la simulation sur Ctrl-C (ou clic Arrêt) sans corrompre
 *   l'état ni perdre un second Ctrl-C pendant l'attente de fermeture de l'affichage.
 * Mécanisme : incrément d'un sig_atomic_t (testé entre deux pas) et envoi de SIGTERM au
 *   consommateur si interrupt_term_pid > 0 ; sigaction() sans SA_RESTART pour que les
 *   appels bloquants remontent EINTR.
 * Invariant garanti : seul le parent traite SIGINT, le pas en cours s'achève proprement,
 *   les fichiers CSV et .obs restent complets.
 * Paramètre clé : WAIT_SLICE_MS (voir include/config.h)
 */
static void on_sigint(int sig) {
    (void)sig;
    if (interrupt_count < SIG_ATOMIC_MAX) {
        interrupt_count++;
    }
    if (interrupt_term_pid > 0) {
        int saved_errno = errno;
        kill((pid_t)interrupt_term_pid, SIGTERM);
        errno = saved_errno;
    }
}

int interrupt_install(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = on_sigint;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGINT, &sa, NULL) != 0) {
        perror("sigaction");
        return -1;
    }
    return 0;
}
