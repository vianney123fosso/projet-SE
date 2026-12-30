/* Rôle : construction du graphe pour route droite 1 voie et anneau fermé.
 * Décisions : D29 (anneau), D40 (moteur sur graphe).
 * Invariants : next = i + 1 (ou -1 en L - 1) sur route ; next = (i + 1) % L sur anneau.
 * Fonctions clés : topo_route_build.
 */
#include "modele/topo.h"
#include <assert.h>
#include <math.h>
#include <stddef.h>

static const double PI = 3.14159265358979323846;

/* Voie 0 (droite) : cellules 0 à L - 1 ; voie 1 (gauche) : L à 2L - 1. */
void topo_route_build(Graph *g, const Params *params) {
    assert(g != NULL && params != NULL);
    int n = params->road_length;
    assert(n >= 1 && params->lanes >= 1 && params->lanes * n <= MAX_CELLS);

    graph_init(g, params->ring, params->lanes, 0);

    for (int lane = 0; lane < params->lanes; lane++) {
        for (int i = 0; i < n; i++) {
            int32_t id;
            if (params->ring) {
                double r = n / (2.0 * PI) - lane;   /* voie de gauche : intérieure */
                double theta = 2.0 * PI * i / n;
                float x = (float)(r * cos(theta));
                float y = (float)(r * sin(theta));
                float angle = (float)(theta + PI / 2.0);
                id = graph_add_cell(g, CELL_RING, lane, -1, x, y, angle);
                g->cells[id].next = lane * n + (i + 1) % n;
            } else {
                id = graph_add_cell(g, CELL_ROAD, lane, -1, (float)i, (float)-lane, 0.0f);
                g->cells[id].next = (i + 1 < n) ? id + 1 : -1;
            }
            if (params->lanes == 2 && lane == 0) {
                g->cells[id].left = id + n;
            } else if (lane == 1) {
                g->cells[id].right = id - n;
            }
        }
    }
}
