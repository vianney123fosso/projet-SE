/* Rôle : tests du graphe de cellules et de la topologie route/anneau.
 * Décisions : D18, D29, D40.
 * Invariants : successeurs et écart conformes à l'indexation de la phase 1.
 * Fonctions clés : topo_route_build, graph_gap.
 */
#include "check.h"
#include "modele/sim.h"
#include "modele/topo.h"

int main(void) {
    static Graph g;
    int occ[8];
    Params params;
    params_default(&params);
    params.road_length = 8;
    for (int c = 0; c < 8; c++) {
        occ[c] = CELL_FREE;
    }
    occ[2] = 0;

    topo_route_build(&g, &params);
    CHECK(g.cell_count == 8 && g.lanes == 1 && g.branches == 0 && !g.ring, "en-tête de la route");
    for (int c = 0; c < 8; c++) {
        CHECK(g.cells[c].id == c && g.cells[c].next == (c < 7 ? c + 1 : -1), "successeur de %d", c);
        CHECK(g.cells[c].alt_next == -1 && g.cells[c].left == -1 && g.cells[c].right == -1,
              "voisins de %d", c);
    }
    CHECK(graph_gap(&g, occ, 0, 5) == 1, "écart jusqu'au véhicule");
    CHECK(graph_gap(&g, occ, 2, 5) == 5, "sortie libre");

    params.ring = true;
    params.alpha = 0.0;
    topo_route_build(&g, &params);
    CHECK(g.ring && g.cells[7].next == 0, "anneau fermé");
    CHECK(graph_gap(&g, occ, 2, 9) == 7, "véhicule seul : écart L - 1 (D29)");
    CHECK(graph_gap(&g, occ, 5, 9) == 4, "écart à travers la frontière");
    return check_report("test_graphe");
}
