/* Rôle : tube de commande visu → parent et application bornée des réglages.
 * Décisions : R65, D26, R24, R25, R68.
 * Invariants : aucun appel bloquant ; les paramètres structurels ne sont pas modifiables.
 */
#define _GNU_SOURCE /* pipe2 */

#include "obs/cmdbus.h"
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <unistd.h>

/* Extrémité de lecture du parent, pour la fermer après fork dans les véhicules. */
static int reader_fd = -1;

/* [CODE CRITIQUE SE : Canal de commande asynchrone visu → parent — R65, D26]
 * Problème : changer les réglages pendant la simulation sans bloquer le pas, sans course avec
 *   les véhicules qui lisent les paramètres en mémoire partagée.
 * Mécanisme : pipe2(O_NONBLOCK | O_CLOEXEC) ; messages de 16 octets (atomiques) ; le parent
 *   seul les lit, en début de pas, pendant que les véhicules attendent leur sémaphore ; chaque
 *   véhicule ferme l'extrémité de lecture héritée.
 * Invariant garanti : les paramètres sont constants pendant un pas ; le parent ne bloque jamais
 *   sur le tube ; les véhicules n'y ont pas accès ; cmd_apply ne laisse jamais G1 strict
 *   (garantie) et la version tolérante actifs ensemble (tâche 11).
 * Paramètre clé : CMD_QMAX_MAX (voir include/config.h)
 */
int cmd_open(int fds[2]) {
    if (pipe2(fds, O_NONBLOCK | O_CLOEXEC) != 0) {
        perror("pipe2");
        return -1;
    }
    reader_fd = fds[0];
    return 0;
}

void cmd_close_in_vehicle(void) {
    if (reader_fd >= 0) {
        close(reader_fd);
        reader_fd = -1;
    }
}

void cmd_close(int fd) {
    if (fd == reader_fd) {
        reader_fd = -1;
    }
    close(fd);
}

bool cmd_send(int fd, int type, double value) {
    /* Parent parti : l'écriture doit échouer, pas tuer l'affichage. */
    signal(SIGPIPE, SIG_IGN);
    CmdMsg msg = {type, 0, value};
    ssize_t n;
    do {
        n = write(fd, &msg, sizeof msg);
    } while (n < 0 && errno == EINTR);
    return n == (ssize_t)sizeof msg;
}

bool cmd_receive(int fd, CmdMsg *msg) {
    ssize_t n;
    do {
        n = read(fd, msg, sizeof *msg);
    } while (n < 0 && errno == EINTR);
    return n == (ssize_t)sizeof *msg;
}

static double clamp(double value, double max) {
    return value < 0.0 ? 0.0 : value > max ? max : value;
}

/* [CODE CRITIQUE SE : Commandes d'ambulance en direct — R64, R65]
 * Problème : modifier γ, la priorité ambulance ou injecter une ambulance sans course avec les
 *   processus véhicules qui lisent les paramètres en mémoire partagée.
 * Mécanisme : messages bornés appliqués par le parent seul en début de pas ; l'injection est
 *   une demande comptée, consommée à la prochaine entrée libre par le parent seul.
 * Invariant garanti : γ reste dans [0, 0.25] ; aucune écriture d'un véhicule dans les réglages.
 * Paramètre clé : CMD_COUNT (voir include/obs/cmdbus.h)
 */
bool cmd_apply(Params *params, const CmdMsg *msg) {
    assert(params != NULL && msg != NULL);
    double v = msg->value;
    if (!isfinite(v)) {
        return false;
    }
    switch (msg->type) {
    case CMD_SET_ALPHA:
        if (params->ring) {
            return false;   /* D29 : pas d'arrivée en anneau */
        }
        params->alpha = clamp(v, 1.0);
        return true;
    case CMD_SET_P:
        params->p = clamp(v, 1.0);
        return true;
    case CMD_SET_GAMMA:
        if (params->ring || (!params->giratoire && params->lanes != 2)) {
            return false;
        }
        params->gamma = clamp(v, 0.25);
        return true;
    case CMD_SET_QMAX:
        if (params->ring) {
            return false;
        }
        /* Une file plus longue que le nouveau seuil n'est pas tronquée : elle se vide. */
        params->queue_max = (int)clamp(v, params->giratoire ? GIR_QUEUE_MAX : CMD_QMAX_MAX);
        return true;
    case CMD_SET_RING_PRIORITY:
    case CMD_SET_EXIT_LAP:
    case CMD_SET_FOLD_LAP:
        if (!params->giratoire) {
            return false;
        }
        *(msg->type == CMD_SET_RING_PRIORITY ? &params->ring_priority
          : msg->type == CMD_SET_EXIT_LAP    ? &params->exit_lap
                                             : &params->fold_lap) = v >= 0.5;
        return true;
    case CMD_SET_BETA:
        if (!params->giratoire) {
            return false;
        }
        params->beta = clamp(v, 1.0);
        return true;
    case CMD_SET_GARANTIE:
    case CMD_SET_TOLERANTE:
    case CMD_SET_ANTIFAMINE:
    case CMD_SET_REGLE_C3:
        if (!params->giratoire) {
            return false;
        }
        *(msg->type == CMD_SET_GARANTIE     ? &params->guarantee
          : msg->type == CMD_SET_TOLERANTE  ? &params->tolerant
          : msg->type == CMD_SET_ANTIFAMINE ? &params->antifamine
                                            : &params->rule_c3) = v >= 0.5;
        /* G1 strict (R70) et tolérante (R71) s'excluent : activer l'une coupe l'autre. */
        if (v >= 0.5 && msg->type == CMD_SET_GARANTIE) {
            params->tolerant = false;
        } else if (v >= 0.5 && msg->type == CMD_SET_TOLERANTE) {
            params->guarantee = false;
        }
        return true;
    case CMD_SET_PRIO_AMB:
        if (params->ring || (!params->giratoire && params->lanes != 2)) {
            return false;
        }
        params->priority = v >= 0.5;
        return true;
    case CMD_INJECT_AMB:
        if (params->ring || (!params->giratoire && params->lanes != 2)) {
            return false;
        }
        params->pending_amb++;
        return true;
    default:
        return false;
    }
}

const char *cmd_name(int type) {
    static const char *const names[CMD_COUNT] = {"?",     "alpha",             "p",
                                                 "gamma", "q_max",             "priorite_anneau",
                                                 "sortie_tour", "rabattement", "beta",
                                                 "garantie", "tolerante", "antifamine",
                                                 "regle_c3", "stop", "reset", "prio_amb",
                                                 "inject_amb"};
    return type > 0 && type < CMD_COUNT ? names[type] : names[0];
}
