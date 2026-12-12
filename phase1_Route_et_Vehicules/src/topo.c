#include "observ.h"
#include <math.h>
#include <string.h>

static const double PI = 3.14159265358979323846;

/* Route : cellules alignées. Anneau : cellules sur un cercle de périmètre L, pour que deux
   cellules voisines soient à une cellule l'une de l'autre le long du cercle. */
void topology_build(ObsTopology *topo, const Params *params) {
    assert(topo != NULL && params != NULL);
    int n = params->road_length;

    memset(topo, 0, sizeof *topo);
    topo->magic = OBS_MAGIC;
    topo->version = OBS_VERSION;
    topo->cell_count = n;
    topo->v_max = params->v_max;
    topo->ring = params->ring ? 1 : 0;
    topo->seed = params->seed;

    for (int i = 0; i < n; i++) {
        ObsCell *cell = &topo->cells[i];
        if (params->ring) {
            double r = n / (2.0 * PI);
            double theta = 2.0 * PI * i / n;
            cell->x = (float)(r * cos(theta));
            cell->y = (float)(r * sin(theta));
            cell->kind = CELL_RING;
            cell->next = (i + 1) % n;
        } else {
            cell->x = (float)i;
            cell->y = 0.0f;
            cell->kind = CELL_ROAD;
            cell->next = i + 1 < n ? i + 1 : -1;
        }
    }
}
