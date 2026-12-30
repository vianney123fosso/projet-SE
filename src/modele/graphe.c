/* Rôle : opérations de base sur le graphe de cellules et calcul d'écart.
 * Décisions : D18 (écart), D29 (anneau), D40 (moteur sur graphe).
 * Invariants : cell_count <= MAX_CELLS, indices valides avant déréférencement.
 * Fonctions clés : graph_init, graph_add_cell, graph_gap.
 */
#include "modele/graphe.h"
#include "modele/sim.h"
#include <assert.h>
#include <string.h>

void graph_init(Graph *g, bool ring, int32_t lanes, int32_t branches) {
    assert(g != NULL);
    memset(g, 0, sizeof *g);
    g->cell_count = 0;
    g->lanes = lanes;
    g->branches = branches;
    g->ring = ring;
}

int32_t graph_add_cell(Graph *g, CellType type, int32_t lane, int32_t branch,
                       float x, float y, float angle) {
    assert(g != NULL);
    assert(g->cell_count >= 0 && g->cell_count < MAX_CELLS);

    int32_t id = g->cell_count++;
    Cell *c = &g->cells[id];
    c->id = id;
    c->type = type;
    c->lane = lane;
    c->branch = branch;
    c->next = -1;
    c->alt_next = -1;
    c->left = -1;
    c->right = -1;
    c->x = x;
    c->y = y;
    c->angle = angle;
    return id;
}

int graph_gap(const Graph *g, const int *occ, int32_t cell_id, int v_max) {
    assert(g != NULL && occ != NULL);
    assert(cell_id >= 0 && cell_id < g->cell_count);
    assert(v_max >= 1);

    int dist = 0;
    int32_t c = cell_id;
    while (dist < v_max) {
        int32_t nxt = g->cells[c].next;
        if (nxt < 0) {
            /* Sortie ouverte : les cellules virtuelles au-delà sont libres (H-02). */
            return v_max;
        }
        if (occ[nxt] != CELL_FREE || nxt == cell_id) {
            break;
        }
        c = nxt;
        dist++;
    }

    assert(dist >= 0 && dist <= v_max && (!g->ring || dist < g->cell_count));
    return dist;
}
