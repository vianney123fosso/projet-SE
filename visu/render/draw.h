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

/* Dessin de la fenêtre. Avec main.c, seul dossier de visu qui utilise raylib (D33, D41). */

/* Clic sur un élément de l'interface. */
typedef enum {
    ACTION_NONE,
    ACTION_DASHBOARD,
    ACTION_GRAPHS,
    ACTION_SE,
    ACTION_PLAY,
    ACTION_PREVIOUS,
    ACTION_NEXT,
    ACTION_SLOWER,
    ACTION_FASTER,
    ACTION_SCENARIO,     /* arg : onglet 0 à 3 */
    ACTION_SET,          /* arg : CMD_SET_*, value : nouvelle valeur */
    ACTION_RESET,
    ACTION_STOP
} ActionType;

typedef struct {
    ActionType type;
    int arg;
    double value;
} Action;

/* Tout ce que montre une image ; aucune donnée de la simulation hors des observations (D35). */
typedef struct {
    const Source *source;        /* historique pour les courbes et les piétons */
    const Observation *obs;      /* observation affichée ; NULL s'il n'y en a aucune */
    const Observation *prev;     /* celle de t - 1, ou NULL */
    const Observation *latest;   /* la plus récente lue : réglages en vigueur */
    long index;                  /* indice de obs dans source */
    float u;                     /* fraction du pas entre prev et obs */
    double time;                 /* secondes, pour le gyrophare */
    Controls *controls;
    const Timeline *timeline;
    bool live;                   /* commandes actives */
    bool dashboard, graphs, se_layer;
    const char *headline;        /* remplace la phrase d'état, ou NULL */
    const char *notice;          /* état final ou avertissement, ou NULL */
    bool warning;                /* notice est un avertissement */
    const char *message;         /* information brève (capture), ou NULL */
} View;

void draw_open(void);            /* charge la police ; la fenêtre doit être ouverte */
void draw_close(void);
Action draw_view(const View *view);

#endif /* DRAW_H */
