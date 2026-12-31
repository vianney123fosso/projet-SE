/* Rôle : canal de commande visu → parent (--cmd-fd), réglages en direct et arrêt.
 * Décisions : R65, D26, D33.
 * Invariants : lecture non bloquante par le parent seul, en début de pas ; valeurs bornées.
 */
#ifndef OBS_CMDBUS_H
#define OBS_CMDBUS_H

#include "../modele/sim.h"
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>

enum {
    CMD_SET_ALPHA = 1,      /* [0, 1] */
    CMD_SET_P,              /* [0, 1] */
    CMD_SET_GAMMA,          /* [0, 0.25], route à 2 voies ou giratoire */
    CMD_SET_QMAX,           /* [0, borne selon la topologie] */
    CMD_SET_RING_PRIORITY,  /* 0 ou 1, giratoire (R24) */
    CMD_SET_EXIT_LAP,       /* 0 attente, 1 tour (R25) */
    CMD_SET_FOLD_LAP,       /* 0 ou 1 (R68) */
    CMD_SET_BETA,           /* [0, 1], giratoire */
    CMD_SET_GARANTIE,       /* 0 ou 1 (R70) */
    CMD_SET_TOLERANTE,      /* 0 ou 1 (R71) */
    CMD_SET_ANTIFAMINE,     /* 0 ou 1 (R72) */
    CMD_SET_REGLE_C3,       /* 0 ou 1 (R46) */
    CMD_STOP,
    CMD_RESET,              /* tâche 12 : repartir de t = 0 avec les réglages en vigueur */
    CMD_SET_PRIO_AMB,       /* 0 ou 1 : priorité ambulance (route 2 voies ou giratoire) */
    CMD_INJECT_AMB,         /* injecter 1 ambulance à la prochaine entrée libre */
    CMD_COUNT
};

/* Message de taille fixe, bien sous PIPE_BUF : une écriture est atomique. */
typedef struct {
    int32_t type;
    int32_t pad;            /* 0 */
    double value;
} CmdMsg;

static_assert(sizeof(CmdMsg) == 16, "taille de CmdMsg");

/* Tube : fds[0] lecture, fds[1] écriture, non bloquants et O_CLOEXEC. Renvoie 0 ou -1. */
int cmd_open(int fds[2]);
/* Ferme, dans un processus véhicule, l'extrémité de lecture héritée du parent. */
void cmd_close_in_vehicle(void);
void cmd_close(int fd);
/* Faux si le tube est plein ou le lecteur parti : la commande est perdue. */
bool cmd_send(int fd, int type, double value);
/* Vrai si un message a été lu ; faux s'il n'y en a pas. */
bool cmd_receive(int fd, CmdMsg *msg);
/* Borne la valeur et l'applique à params. Faux : commande refusée (type ou topologie). */
bool cmd_apply(Params *params, const CmdMsg *msg);
const char *cmd_name(int type);

#endif /* OBS_CMDBUS_H */
