/* Rôle : interface de la géométrie de la scène (tâche 12).
 * Décisions : D33, D35, D41.
 * Invariants : sans raylib ; ne lit que la topologie et les observations (D35).
 * Fonctions clés : layout_vehicle, layout_cell.
 */
#ifndef LAYOUT_H
#define LAYOUT_H

#include "obs/observ.h"

/* Repère de la scène : 1500 x 1000, y vers le bas (celui du SVG de la maquette). */
#define SCENE_CX 750.0f
#define SCENE_CY 500.0f

/* Gabarit de la berline de la maquette. */
#define CAR_LENGTH 46.0f
#define CAR_WIDTH 24.0f

/* Anneau : rayons des voies (extérieure, intérieure), agrandis (+35 %) pour la lisibilité. */
#define RING_R_OUTER 250.0f
#define RING_R_INNER 182.0f

/* Branches : distance au centre des passages piétons, et écart des files à l'axe. */
#define CROSSWALK_D 338.0f
#define FILE_NEAR 27.0f      /* file 1 (gauche du conducteur) */
#define FILE_FAR 81.0f       /* file 0 */

typedef struct {
    float x, y;
    float angle;             /* cap en degrés, 0 vers la droite, sens horaire à l'écran */
    float length, width;     /* taille du véhicule à cet endroit */
} Pose;

/* Point à la distance d du centre sur la branche (0 est, 1 nord, 2 ouest, 3 sud), décalé de
   offset vers le côté des files entrantes. */
void layout_branch(int branch, float d, float offset, float *x, float *y);

/* Véhicule arrêté sur la cellule. */
void layout_cell(const ObsTopology *topo, int cell, Pose *out);

/* Véhicule entre deux observations consécutives, u dans [0, 1]. prev NULL : il apparaît (entrée) ;
   cur NULL : il disparaît (sortie). Les deux ne sont pas NULL à la fois. */
void layout_vehicle(const ObsTopology *topo, const ObsVehicle *prev, const ObsVehicle *cur,
                    float u, Pose *out);

/* Route droite repliée en rangées : nombre de rangées, cases par rangée, ordonnée d'une rangée. */
void layout_road(const ObsTopology *topo, int *rows, int *per_row);
float layout_row_y(int row, int rows);

/* Anneau seul (-A) : rayon de la voie 0. */
#define LOOP_RADIUS 330.0f

#endif /* LAYOUT_H */
