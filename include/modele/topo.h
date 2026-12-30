/* Rôle : construction de la topologie (route 1 voie et anneau) sur le graphe de cellules.
 * Décisions : D29 (anneau), D40 (moteur sur graphe).
 * Invariants : cell_count == params->road_length, coordonnées et tangentes exactes.
 * Fonctions clés : topo_route_build.
 */
#ifndef MODELE_TOPO_H
#define MODELE_TOPO_H

#include "graphe.h"
#include "sim.h"

/* Construit le graphe de la route ouverte ou de l'anneau selon params. */
void topo_route_build(Graph *g, const Params *params);

#endif /* MODELE_TOPO_H */
