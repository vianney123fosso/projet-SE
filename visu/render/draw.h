/* Rôle : interface du dessin.
 * Décisions : D33, D35, D41.
 * Invariants : raylib confinée à l'affichage.
 * Fonctions clés : draw_*.
 */
#ifndef DRAW_H
#define DRAW_H

#include "../dashboard.h"
#include "../layout.h"
#include "../timeline.h"

/* Dessin de la fenêtre. Avec main.c, seul fichier de visu qui utilise raylib (D33, D41). */

/* Panneau du direct (G4) : la simulation vue par l'affichage. */
typedef struct {
    long pid;                    /* processus « simulation » */
    const char *state;
    bool alert;                  /* panne ou parent disparu */
    long lead, slots;            /* observations en attente dans le tampon, K_obs */
    bool can_stop;               /* bouton actif */
    bool stop_sent;
} Panel;

/* Clic sur un bouton : type CMD_SET_* avec son sens, ou ACTION_*. */
enum { ACTION_DASHBOARD = 100, ACTION_GRAPHS = 101 };
typedef struct {
    int type;                    /* 0 : aucun clic */
    int direction;               /* -1 ou +1 */
} Action;

/* Tout ce que montre une image ; aucune donnée de la simulation hors de l'observation (D35). */
typedef struct {
    const ObsTopology *topo;
    const Observation *obs;      /* NULL si l'enregistrement n'a aucune observation */
    const Observation *latest;   /* la plus récente lue : réglages en vigueur */
    const Source *source;        /* historique pour les mesures et les graphes */
    Controls *controls;
    bool dashboard, graphs;
    const Timeline *timeline;
    const Panel *panel;          /* NULL en relecture */
    const char *title;           /* nom du fichier, ou « en direct » */
    const char *notice;          /* état final ou avertissement, ou NULL */
    bool warning;                /* notice est un avertissement */
    const char *message;         /* information brève (capture), ou NULL */
    double frame_ms;             /* durée de l'image précédente, attente comprise */
    double work_ms;              /* dont lecture et dessin */
} View;

void draw_open(void);            /* charge la police ; la fenêtre doit être ouverte */
void draw_close(void);
Action draw_view(const View *view);
/* Clic gauche sur le bouton d'arrêt pendant cette image. */
bool draw_stop_clicked(void);

#endif /* DRAW_H */
