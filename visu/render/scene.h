/* Rôle : scène, repère 1500 × 1000 de docs/maquette/maquette-giratoire.html.
 * Décisions : D33, D41.
 */
#ifndef SCENE_H
#define SCENE_H

#include "../layout.h"

/* Fond (sol, chaussées, marquages) selon la topologie, puis arbres par-dessus les véhicules. */
void scene_background(const ObsTopology *topo);
void scene_foreground(const ObsTopology *topo);
/* Véhicule et son état : feux stop, contour de famine, gyrophare animé par time (secondes). */
void scene_car(const Pose *pose, const ObsVehicle *car, double time);
/* Piéton de la maquette ; rank choisit la couleur du vêtement. */
void scene_pedestrian(float x, float y, int rank);

#endif /* SCENE_H */
