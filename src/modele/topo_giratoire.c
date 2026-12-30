/* Rôle : graphe et coordonnées de dessin du giratoire ; aiguillage des topologies.
 * Décisions : R18 à R20, R22, R49, R60, R77 ; D40.
 * Invariants : cell_count == GIR_CELLS <= MAX_CELLS ; numérotation de modele/giratoire.h.
 */
#include "modele/giratoire.h"
#include "modele/topo.h"
#include <assert.h>
#include <math.h>
#include <stddef.h>

static const double PI = 3.14159265358979323846;

/* Rayons de dessin, en cellules : un peu plus que N / 2π pour que la voie intérieure respire. */
#define RADIUS_OUTER 8.0
#define RADIUS_INNER 6.8
/* Écart des files à l'axe de la branche : voie 0 (droite du conducteur) la plus éloignée. */
static const double FILE_OFFSET[2] = {2.7, 1.55};

/* Cellule d'une branche : à la distance r du centre, décalée de side à gauche de l'axe (vu du
   centre), orientée selon heading. */
static void add_branch_cell(Graph *g, CellType type, int lane, int branch, double axis, double r,
                            double side, double heading) {
    float x = (float)(r * cos(axis) - side * sin(axis));
    float y = (float)(r * sin(axis) + side * cos(axis));
    graph_add_cell(g, type, lane, branch, x, y, (float)heading);
}

void topo_giratoire_build(Graph *g, const Params *params) {
    assert(g != NULL && params != NULL && params->giratoire);
    assert(GIR_CELLS <= MAX_CELLS && GIR_RING % GIR_BRANCHES == 0);

    graph_init(g, false, 2, GIR_BRANCHES);

    /* Anneau, sens trigonométrique. */
    for (int lane = 0; lane < 2; lane++) {
        double r = lane == 0 ? RADIUS_OUTER : RADIUS_INNER;
        for (int i = 0; i < GIR_RING; i++) {
            /* Décalage d'une demi-cellule : sortie et entrée de part et d'autre d'un axe droit. */
            double theta = 2.0 * PI * (i - 0.5) / GIR_RING;
            int32_t id = graph_add_cell(g, CELL_RING, lane, -1, (float)(r * cos(theta)),
                                        (float)(r * sin(theta)), (float)(theta + PI / 2.0));
            g->cells[id].next = gir_ring_cell(lane, (i + 1) % GIR_RING);
            g->cells[id].left = lane == 0 ? gir_ring_cell(1, i) : -1;
            g->cells[id].right = lane == 1 ? gir_ring_cell(0, i) : -1;
        }
    }
    /* Files entrantes : à droite en roulant vers le centre, soit côté entrée de l'anneau. */
    for (int file = 0; file < GIR_FILES; file++) {
        int k = file / 2, lane = file % 2;
        double axis = 2.0 * PI * gir_exit_pos(k) / GIR_RING;
        for (int i = 0; i < BRANCH_LEN_IN; i++) {
            add_branch_cell(g, CELL_ENTRY, lane, k, axis, RADIUS_OUTER + BRANCH_LEN_IN - i,
                            FILE_OFFSET[lane], axis + PI);
            int32_t id = gir_entry_cell(file, i);
            /* File gauche : vers l'intérieure en traversant l'extérieure (R60). */
            g->cells[id].next = i + 1 < BRANCH_LEN_IN ? id + 1
                                                      : gir_ring_cell(lane, gir_entry_pos(k));
        }
    }
    /* Files sortantes ; seule la voie extérieure de l'anneau y mène (R60). */
    for (int file = 0; file < GIR_FILES; file++) {
        int k = file / 2, lane = file % 2;
        double axis = 2.0 * PI * gir_exit_pos(k) / GIR_RING;
        for (int i = 0; i < BRANCH_LEN_OUT; i++) {
            add_branch_cell(g, CELL_EXIT, lane, k, axis, RADIUS_OUTER + 1 + i, -FILE_OFFSET[lane],
                            axis);
            int32_t id = gir_exit_cell(file, i);
            g->cells[id].next = i + 1 < BRANCH_LEN_OUT ? id + 1 : -1;
        }
    }
    for (int k = 0; k < GIR_BRANCHES; k++) {
        g->cells[gir_ring_cell(0, gir_exit_pos(k))].alt_next = gir_exit_cell(2 * k, 0);
    }
    assert(g->cell_count == GIR_CELLS);
}

void topo_build(Graph *g, const Params *params) {
    if (params->giratoire) {
        topo_giratoire_build(g, params);
    } else {
        topo_route_build(g, params);
    }
}
