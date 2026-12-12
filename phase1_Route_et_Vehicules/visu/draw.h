#ifndef DRAW_H
#define DRAW_H

#include "layout.h"
#include "timeline.h"

/* Dessin de la fenêtre. Avec main.c, seul fichier de visu qui utilise raylib (D33, D41). */

/* Tout ce que montre une image ; aucune donnée de la simulation hors de l'observation (D35). */
typedef struct {
    const ObsTopology *topo;
    const Observation *obs;      /* NULL si l'enregistrement n'a aucune observation */
    const Timeline *timeline;
    const char *title;           /* nom du fichier */
    const char *notice;          /* état final ou avertissement, ou NULL */
    bool warning;                /* notice est un avertissement */
    const char *message;         /* information brève (capture), ou NULL */
    double frame_ms;             /* durée de l'image précédente, attente comprise */
    double work_ms;              /* dont lecture et dessin */
} View;

void draw_open(void);            /* charge la police ; la fenêtre doit être ouverte */
void draw_close(void);
void draw_view(const View *view);

#endif /* DRAW_H */
