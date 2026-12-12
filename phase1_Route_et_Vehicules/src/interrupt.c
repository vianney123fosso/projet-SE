#define _POSIX_C_SOURCE 200809L /* sigaction avec -std=c11 */

#include "interrupt.h"
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

volatile sig_atomic_t interrupt_count = 0;
volatile sig_atomic_t interrupt_term_pid = 0;

/* Ctrl-C : un compteur change ; le programme le teste entre deux pas (D37). kill est sûre dans
   un gestionnaire (man 7 signal-safety). */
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
    /* Pas de SA_RESTART : les attentes interrompues sont relancées explicitement (R1). */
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
