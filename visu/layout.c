/* Rôle : position, cap et taille des véhicules dans la scène, et interpolation entre deux pas.
 * Décisions : D33, D35, D41.
 * Invariants : sans raylib. Un véhicule suit les cellules de son trajet, à la même fraction u que
 *   les autres : deux véhicules d'une même file gardent au moins un pas d'écart.
 * Fonctions clés : layout_vehicle.
 */
#include "layout.h"
#include "modele/giratoire.h"
#include <math.h>

static const float PI_F = 3.14159265358979f;

#define ROW_CELLS 30       /* route : 50 unités par case, la berline tient entière */
#define ROWS_MAX 4
#define ROW_GAP 260.0f
#define LANE_HALF 40.0f    /* route à deux voies : axes des voies de part et d'autre */
#define D_NEAR 300.0f      /* dernière case entrante et première sortante */
#define BRANCH_PITCH 38.0f
#define PATH_STEPS 14      /* v_max + 1 au plus, et de la marge */

static float car_length(float pitch) {
    return fminf(CAR_LENGTH, 0.88f * pitch);
}

static void set_size(Pose *out, float pitch) {
    out->length = car_length(pitch);
    out->width = fminf(CAR_WIDTH, fmaxf(16.0f, 0.6f * out->length));
    if (pitch < 18.0f) {
        out->width = fminf(out->width, 0.8f * pitch);
    }
}

void layout_branch(int branch, float d, float offset, float *x, float *y) {
    float a = (float)branch * PI_F / 2.0f;
    *x = SCENE_CX + d * cosf(a) - offset * sinf(a);
    *y = SCENE_CY - (d * sinf(a) + offset * cosf(a));
}

/* ---------- Route droite ---------- */

void layout_road(const ObsTopology *topo, int *rows, int *per_row) {
    int length = topo->cell_count / topo->lanes;
    int r = (length + ROW_CELLS - 1) / ROW_CELLS;
    r = r > ROWS_MAX ? ROWS_MAX : r < 1 ? 1 : r;
    *rows = r;
    *per_row = r == 1 && length < ROW_CELLS ? length : (length + r - 1) / r;
}

float layout_row_y(int row, int rows) {
    return SCENE_CY + ((float)row - (float)(rows - 1) / 2.0f) * ROW_GAP;
}

/* s : position le long de la route, continue ; lane : voie, continue (0 à droite, en bas). */
static void road_pose(const ObsTopology *topo, float s, float lane, Pose *out) {
    int rows, per_row;
    layout_road(topo, &rows, &per_row);
    float pitch = 1500.0f / (float)per_row;
    int row = (int)floorf((s + 0.5f) / (float)per_row);
    row = row < 0 ? 0 : row >= rows ? rows - 1 : row;
    out->x = (s - (float)(row * per_row) + 0.5f) * pitch;
    float offset = topo->lanes == 2 ? LANE_HALF * (1.0f - 2.0f * lane) : 0.0f;
    out->y = layout_row_y(row, rows) + offset;
    out->angle = 0.0f;
    set_size(out, pitch);
}

/* ---------- Anneau seul (-A) ---------- */

static void loop_pose(const ObsTopology *topo, float s, float lane, Pose *out) {
    int length = topo->cell_count / topo->lanes;
    float r = LOOP_RADIUS - 50.0f * lane;
    float theta = 2.0f * PI_F * s / (float)length;
    out->x = SCENE_CX + r * cosf(theta);
    out->y = SCENE_CY - r * sinf(theta);
    out->angle = -(theta * 180.0f / PI_F + 90.0f);
    set_size(out, 2.0f * PI_F * r / (float)length);
}

/* ---------- Giratoire ---------- */

/* Case d'un trajet : cellule de la topologie, décalée de over cases au-delà du bout de sa file
   (négatif avant l'entrée, positif après la sortie : hors de la scène). */
typedef struct {
    int cell, over;
} Node;

static float ring_theta(float pos) {
    return 2.0f * PI_F * (pos - 0.5f) / (float)GIR_RING;
}

static void ring_pose(float pos, float lane, Pose *out) {
    float r = RING_R_OUTER + (RING_R_INNER - RING_R_OUTER) * lane;
    float theta = ring_theta(pos);
    out->x = SCENE_CX + r * cosf(theta);
    out->y = SCENE_CY - r * sinf(theta);
    out->angle = -(theta * 180.0f / PI_F + 90.0f);
    set_size(out, 2.0f * PI_F * r / (float)GIR_RING);
}

/* k : cases depuis l'anneau. Le passage piéton (k = 1) est à CROSSWALK_D. */
static float branch_distance(int k) {
    return k <= 1 ? D_NEAR + (CROSSWALK_D - D_NEAR) * (float)k
                  : CROSSWALK_D + BRANCH_PITCH * (float)(k - 1);
}

static void node_pose(const ObsTopology *topo, Node node, Pose *out) {
    const ObsCell *cell = &topo->cells[node.cell];
    if (cell->kind == CELL_RING) {
        ring_pose((float)(node.cell % GIR_RING), (float)cell->lane, out);
        return;
    }
    bool entry = cell->kind == CELL_ENTRY;
    int file = 2 * cell->branch + cell->lane;
    int i = node.cell - (entry ? gir_entry_cell(file, 0) : gir_exit_cell(file, 0)) + node.over;
    int k = entry ? BRANCH_LEN_IN - 1 - i : i;
    float offset = cell->lane == 0 ? FILE_FAR : FILE_NEAR;
    layout_branch(cell->branch, branch_distance(k), entry ? offset : -offset, &out->x, &out->y);
    float axis = (float)cell->branch * 90.0f;
    out->angle = entry ? -(axis + 180.0f) : -axis;
    set_size(out, k <= 1 ? CROSSWALK_D - D_NEAR : BRANCH_PITCH);
}

/* Cases suivant cell : le successeur, et la bifurcation de sortie. */
static int find_path(const ObsTopology *topo, int cell, int target, int depth, int *path) {
    path[0] = cell;
    if (cell == target) {
        return 1;
    }
    if (depth <= 1) {
        return 0;
    }
    const int next[2] = {topo->cells[cell].next, topo->cells[cell].alt_next};
    for (int k = 0; k < 2; k++) {
        if (next[k] >= 0) {
            int n = find_path(topo, next[k], target, depth - 1, path + 1);
            if (n > 0) {
                return n + 1;
            }
        }
    }
    return 0;
}

/* Courbe de Bézier entre deux poses, à la fraction f ; start et end : longueur des tangentes,
   en fraction de la corde. */
static void curve(const Pose *a, const Pose *b, float start, float end, float f, Pose *out) {
    float d = hypotf(b->x - a->x, b->y - a->y), h = d * start, e = d * end;
    float ra = a->angle * PI_F / 180.0f, rb = b->angle * PI_F / 180.0f;
    float x1 = a->x + h * cosf(ra), y1 = a->y + h * sinf(ra);
    float x2 = b->x - e * cosf(rb), y2 = b->y - e * sinf(rb);
    float g = 1.0f - f;
    out->x = g * g * g * a->x + 3 * g * g * f * x1 + 3 * g * f * f * x2 + f * f * f * b->x;
    out->y = g * g * g * a->y + 3 * g * g * f * y1 + 3 * g * f * f * y2 + f * f * f * b->y;
    float dx = g * g * (x1 - a->x) + 2 * g * f * (x2 - x1) + f * f * (b->x - x2);
    float dy = g * g * (y1 - a->y) + 2 * g * f * (y2 - y1) + f * f * (b->y - y2);
    out->angle = hypotf(dx, dy) > 0.01f ? atan2f(dy, dx) * 180.0f / PI_F : a->angle;
    out->length = a->length + (b->length - a->length) * f;
    out->width = a->width + (b->width - a->width) * f;
}

static void gir_path_pose(const ObsTopology *topo, const Node *nodes, int count, float u,
                          Pose *out) {
    if (count == 1) {
        node_pose(topo, nodes[0], out);
        return;
    }
    float s = u * (float)(count - 1);
    int i = (int)s;
    i = i > count - 2 ? count - 2 : i;
    float f = s - (float)i;
    const ObsCell *c0 = &topo->cells[nodes[i].cell], *c1 = &topo->cells[nodes[i + 1].cell];
    if (c0->kind == CELL_RING && c1->kind == CELL_RING) {
        int p0 = nodes[i].cell % GIR_RING, p1 = nodes[i + 1].cell % GIR_RING;
        int delta = (p1 - p0 + GIR_RING) % GIR_RING;
        float smooth = f * f * (3.0f - 2.0f * f);
        float lane = (float)c0->lane + smooth * (float)(c1->lane - c0->lane);
        ring_pose((float)p0 + f * (float)delta, lane, out);
        if (c0->lane != c1->lane && delta > 0) {
            float r = RING_R_OUTER + (RING_R_INNER - RING_R_OUTER) * lane;
            float dr = (RING_R_INNER - RING_R_OUTER) * (float)(c1->lane - c0->lane)
                       * 6.0f * f * (1.0f - f);
            float dtheta = 2.0f * PI_F * (float)delta / (float)GIR_RING;
            float theta = ring_theta((float)p0 + f * (float)delta);
            float dx = dr * cosf(theta) - r * sinf(theta) * dtheta;
            float dy = -(dr * sinf(theta) + r * cosf(theta) * dtheta);
            if (hypotf(dx, dy) > 0.01f) {
                out->angle = atan2f(dy, dx) * 180.0f / PI_F;
            }
        }
        return;
    }
    Pose a, b;
    node_pose(topo, nodes[i], &a);
    node_pose(topo, nodes[i + 1], &b);
    bool entering = c0->kind != CELL_RING && c1->kind == CELL_RING;
    bool leaving = c0->kind == CELL_RING && c1->kind != CELL_RING;
    /* En entrant, la voiture file droit puis pivote à la fin ; à la sortie, elle pivote dès le
       début : sinon son coin touche le voisin arrêté. */
    /* Longueurs réglées sur la mesure de recouvrement de tests/test_visu.c. */
    float start = entering ? (c1->lane ? 0.6f : 0.5f) : leaving ? 0.2f : 1.0f / 3;
    float end = entering ? (c1->lane ? 0.05f : 0.2f) : leaving ? 0.2f : 1.0f / 3;
    curve(&a, &b, start, end, f, out);
}

static void gir_vehicle(const ObsTopology *topo, const ObsVehicle *prev, const ObsVehicle *cur,
                        float u, Pose *out) {
    Node nodes[PATH_STEPS + 1];
    int count = 0;
    if (prev == NULL) {
        /* Entrée : arrivée depuis l'amont de la case, hors de la scène. */
        for (int back = cur->v + 1; back >= 0 && count < PATH_STEPS; back--) {
            nodes[count++] = (Node){cur->cell, -back};
        }
    } else if (cur == NULL) {
        for (int ahead = 0; ahead <= prev->v + 1 && count < PATH_STEPS; ahead++) {
            nodes[count++] = (Node){prev->cell, ahead};
        }
    } else {
        const ObsCell *a = &topo->cells[prev->cell], *b = &topo->cells[cur->cell];
        if (a->kind == CELL_RING && b->kind == CELL_RING) {
            /* Polaire (r, θ), sens trigonométrique ; rayon lissé par smoothstep au changement de voie. */
            int p0 = prev->cell % GIR_RING, p1 = cur->cell % GIR_RING;
            int delta = (p1 - p0 + GIR_RING) % GIR_RING;
            float smooth = u * u * (3.0f - 2.0f * u);
            float lane = (float)a->lane + smooth * (float)(b->lane - a->lane);
            ring_pose((float)p0 + u * (float)delta, lane, out);
            if (a->lane != b->lane && delta > 0) {
                float r = RING_R_OUTER + (RING_R_INNER - RING_R_OUTER) * lane;
                float dr = (RING_R_INNER - RING_R_OUTER) * (float)(b->lane - a->lane)
                           * 6.0f * u * (1.0f - u);
                float dtheta = 2.0f * PI_F * (float)delta / (float)GIR_RING;
                float theta = ring_theta((float)p0 + u * (float)delta);
                float dx = dr * cosf(theta) - r * sinf(theta) * dtheta;
                float dy = -(dr * sinf(theta) + r * cosf(theta) * dtheta);
                if (hypotf(dx, dy) > 0.01f) {
                    out->angle = atan2f(dy, dx) * 180.0f / PI_F;
                }
            }
            return;
        }
        int path[PATH_STEPS];
        int n = find_path(topo, prev->cell, cur->cell, PATH_STEPS - 1, path);
        if (n == 0 && a->kind == CELL_RING && a->lane == 1) {
            /* Rabattement puis sortie dans le même pas. */
            n = find_path(topo, prev->cell - GIR_RING, cur->cell, PATH_STEPS - 1, path);
            if (n > 0) {
                path[0] = prev->cell;
            }
        }
        if (n == 0) {
            path[n++] = cur->cell;
        }
        for (int k = 0; k < n; k++) {
            nodes[count++] = (Node){path[k], 0};
        }
    }
    gir_path_pose(topo, nodes, count, u, out);
}

/* ---------- Commun ---------- */

void layout_vehicle(const ObsTopology *topo, const ObsVehicle *prev, const ObsVehicle *cur,
                    float u, Pose *out) {
    assert(topo != NULL && out != NULL && (prev != NULL || cur != NULL));
    u = u < 0.0f ? 0.0f : u > 1.0f ? 1.0f : u;
    if (cur != NULL && u >= 1.0f) {
        layout_cell(topo, cur->cell, out);
        return;
    }
    if (topo->branches > 0) {
        gir_vehicle(topo, prev, cur, u, out);
        return;
    }
    int length = topo->cell_count / topo->lanes;
    float s0, s1, l0, l1;
    if (prev == NULL) {
        s1 = (float)(cur->cell % length);
        s0 = s1 - (float)(cur->v + 1);
        l0 = l1 = (float)(cur->cell / length);
    } else if (cur == NULL) {
        s0 = (float)(prev->cell % length);
        s1 = s0 + (float)(prev->v + 1);
        l0 = l1 = (float)(prev->cell / length);
    } else {
        s0 = (float)(prev->cell % length);
        s1 = (float)(cur->cell % length);
        if (topo->ring && s1 < s0) {
            s1 += (float)length;
        }
        l0 = (float)(prev->cell / length);
        l1 = (float)(cur->cell / length);
    }
    float s = s0 + u * (s1 - s0);
    float lane = l0 + (l1 - l0) * u * u * (3.0f - 2.0f * u);
    if (topo->ring) {
        loop_pose(topo, s, lane, out);
        return;
    }
    road_pose(topo, s, lane, out);
    /* Cap incliné par tangente réelle pendant un changement de voie. */
    if (l1 != l0) {
        int rows, per_row;
        layout_road(topo, &rows, &per_row);
        float dx = fmaxf(s1 - s0, 1.0f) * 1500.0f / (float)per_row;
        float dy = (l0 - l1) * 2.0f * LANE_HALF * 6.0f * u * (1.0f - u);
        out->angle = atan2f(dy, dx) * 180.0f / PI_F;
    }
}

void layout_cell(const ObsTopology *topo, int cell, Pose *out) {
    assert(topo != NULL && out != NULL && cell >= 0 && cell < topo->cell_count);
    if (topo->branches > 0) {
        node_pose(topo, (Node){cell, 0}, out);
        return;
    }
    int length = topo->cell_count / topo->lanes;
    if (topo->ring) {
        loop_pose(topo, (float)(cell % length), (float)(cell / length), out);
    } else {
        road_pose(topo, (float)(cell % length), (float)(cell / length), out);
    }
}
