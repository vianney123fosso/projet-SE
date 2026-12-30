/* Rôle : interface de la géométrie d'affichage.
 * Décisions : D33, D35, D41.
 * Invariants : sans raylib.
 * Fonctions clés : layout_compute.
 */
#ifndef LAYOUT_H
#define LAYOUT_H

#include "obs/observ.h"

/* Passage des coordonnées de la topologie (en cellules, y vers le haut) aux pixels (y vers le
   bas), et couleurs. Aucune dépendance graphique. */

typedef struct {
    float x, y, width, height;
} LayoutArea;

typedef struct {
    unsigned char r, g, b;
} LayoutColor;

typedef struct {
    float scale;                         /* pixels par cellule */
    float x[ROAD_LENGTH_MAX];            /* centre de chaque cellule, en pixels */
    float y[ROAD_LENGTH_MAX];
    float angle[ROAD_LENGTH_MAX];        /* direction de circulation, en degrés, sens horaire */
} Layout;

/* Place la topologie au centre de area, à la plus grande échelle qui tient (bornée). */
void layout_init(Layout *layout, const ObsTopology *topo, LayoutArea area);
/* Une couleur par vitesse, de 0 (foncé) à v_max (clair). */
LayoutColor layout_speed_color(int v, int v_max);

#endif /* LAYOUT_H */
