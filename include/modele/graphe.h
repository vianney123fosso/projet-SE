/* Rôle : représentation du réseau routier comme graphe de cellules générique.
 * Décisions : D15 (exclusion), D18 (écart), D29 (anneau), D40 (unification).
 * Invariants : id dans [0, cell_count - 1], cell_count <= MAX_CELLS.
 * Fonctions clés : graph_init, graph_add_cell, graph_gap.
 */
#ifndef MODELE_GRAPHE_H
#define MODELE_GRAPHE_H

#include "../config.h"
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    CELL_ROAD = 0,
    CELL_RING = 1,
    CELL_ENTRY = 2,
    CELL_EXIT = 3,
    CELL_CONFLICT = 4,
    CELL_CROSSWALK = 5
} CellType;

typedef struct {
    int32_t id;          /* indice dans le graphe [0, cell_count - 1] */
    CellType type;
    int32_t lane;        /* indice de voie (0 = droite / externe) */
    int32_t branch;      /* indice de branche (-1 sur route simple ou anneau) */
    int32_t next;        /* successeur principal, -1 si sortie */
    int32_t alt_next;    /* bifurcation (giratoire), -1 sinon */
    int32_t left;        /* cellule voisine à gauche (2 voies), -1 sinon */
    int32_t right;       /* cellule voisine à droite (2 voies), -1 sinon */
    float x, y;          /* coordonnées de dessin en unités de cellule */
    float angle;         /* orientation tangente en radians */
} Cell;

typedef struct {
    int32_t cell_count;
    int32_t lanes;
    int32_t branches;
    bool ring;
    Cell cells[MAX_CELLS];
} Graph;

/* Initialise un graphe vide. */
void graph_init(Graph *g, bool ring, int32_t lanes, int32_t branches);

/* Ajoute une cellule et renvoie son id dans [0, MAX_CELLS - 1]. */
int32_t graph_add_cell(Graph *g, CellType type, int32_t lane, int32_t branch,
                       float x, float y, float angle);

/* Nombre de cellules libres devant cell_id le long de next, plafonné à v_max. */
int graph_gap(const Graph *g, const int *occ, int32_t cell_id, int v_max);

#endif /* MODELE_GRAPHE_H */
