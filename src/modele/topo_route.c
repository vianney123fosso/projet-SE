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

void topo_route_build(Graph *g, const Params *params) {
    assert(g != NULL && params != NULL);
    int n = params->road_length;
    assert(n >= 1 && n <= MAX_CELLS);

    graph_init(g, params->ring, 1, 0);

    for (int i = 0; i < n; i++) {
        if (params->ring) {
            double r = n / (2.0 * PI);
            double theta = 2.0 * PI * i / n;
            float x = (float)(r * cos(theta));
            float y = (float)(r * sin(theta));
            float angle = (float)(theta + PI / 2.0);
            int32_t id = graph_add_cell(g, CELL_RING, 0, -1, x, y, angle);
            g->cells[id].next = (i + 1) % n;
        } else {
            int32_t id = graph_add_cell(g, CELL_ROAD, 0, -1, (float)i, 0.0f, 0.0f);
            g->cells[id].next = (i + 1 < n) ? (i + 1) : -1;
        }
    }
}
