/* Rôle : mesures et réglages du tableau de bord, calculés depuis les observations gardées.
 * Décisions : D33, D35, R65.
 * Invariants : sans raylib ; aucun calcul demandé au moteur.
 */
#ifndef DASHBOARD_H
#define DASHBOARD_H

#include "obs/cmdbus.h"
#include "source.h"

#define RATE_WINDOW 30   /* pas de la fenêtre glissante du débit */

typedef struct {
    double exit_rate;    /* sorties par pas sur les RATE_WINDOW derniers pas */
    double loss_ratio;   /* perdues / arrivées depuis t = 0 */
    double occupancy;    /* part des cellules occupées : anneau, sinon route */
    double occ_int, occ_ext;   /* giratoire : part de chaque voie d'anneau */
    double speed;        /* vitesse moyenne des présents */
    long queue, lost, stopped;
} Metrics;

/* Mesures à l'observation index, first <= index < count. */
void metrics_at(const Source *source, long index, Metrics *out);

/* Valeurs demandées et pas encore vues dans une observation. */
typedef struct {
    bool pending[CMD_COUNT];
    double wanted[CMD_COUNT];
} Controls;

/* Valeur à montrer : la demande en attente, sinon celle de la dernière observation. */
double controls_value(Controls *controls, const Observation *latest, int type);
/* Vrai si le réglage a un sens pour cette topologie. */
bool controls_available(const ObsTopology *topo, int type);
/* Valeur après un clic sur - (direction < 0) ou + ; un interrupteur bascule. */
double controls_next(const ObsTopology *topo, int type, double value, int direction);
/* Envoie value au parent ; sans effet hors du direct. */
void controls_set(Controls *controls, Source *source, int type, double value);
/* Envoie la nouvelle valeur au parent ; sans effet hors du direct. */
void controls_change(Controls *controls, Source *source, const Observation *latest, int type,
                     int direction);

/* Scénarios 1 à 3 du giratoire (tâche 12) : réglages envoyés au parent, puis CMD_RESET. */
#define PRESET_COUNT 3
void preset_apply(Controls *controls, Source *source, int preset);
/* Scénario dont tous les réglages sont en vigueur, ou -1. */
int preset_match(Controls *controls, const Observation *latest);

/* Phrase d'état : ce qui se passe et où. */
void dashboard_phrase(const ObsTopology *topo, const Observation *obs, char *text, size_t size);

#endif /* DASHBOARD_H */
