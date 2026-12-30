/* Rôle : position des cellules à l'écran.
 * Décisions : D33, D35, D41.
 * Invariants : sans raylib.
 * Fonctions clés : layout_compute.
 */
#include "layout.h"
#include <math.h>

/* Sans cette borne, une route de quelques cellules remplirait la fenêtre. */
#define SCALE_MAX 48.0f

static const double DEGREES = 180.0 / 3.14159265358979323846;

void layout_init(Layout *layout, const ObsTopology *topo, LayoutArea area) {
    assert(layout != NULL && topo != NULL);
    assert(topo->cell_count >= 1 && topo->cell_count <= ROAD_LENGTH_MAX);
    int n = topo->cell_count;

    /* Boîte englobante des centres, élargie d'une demi-cellule de chaque côté. */
    float min_x = topo->cells[0].x, max_x = min_x;
    float min_y = topo->cells[0].y, max_y = min_y;
    for (int i = 1; i < n; i++) {
        min_x = fminf(min_x, topo->cells[i].x);
        max_x = fmaxf(max_x, topo->cells[i].x);
        min_y = fminf(min_y, topo->cells[i].y);
        max_y = fmaxf(max_y, topo->cells[i].y);
    }
    layout->scale = fminf(area.width / (max_x - min_x + 1.0f), area.height / (max_y - min_y + 1.0f));
    layout->scale = fminf(layout->scale, SCALE_MAX);

    float center_x = area.x + area.width / 2.0f;
    float center_y = area.y + area.height / 2.0f;
    int previous[ROAD_LENGTH_MAX];
    for (int i = 0; i < n; i++) {
        layout->x[i] = center_x + (topo->cells[i].x - (min_x + max_x) / 2.0f) * layout->scale;
        layout->y[i] = center_y - (topo->cells[i].y - (min_y + max_y) / 2.0f) * layout->scale;
        previous[i] = -1;
    }
    for (int i = 0; i < n; i++) {
        int next = topo->cells[i].next;
        if (next >= 0 && next < n) {
            previous[next] = i;
        }
    }
    /* Direction : de la cellule précédente à la suivante, soit la tangente sur un cercle. */
    for (int i = 0; i < n; i++) {
        int next = topo->cells[i].next;
        int from = previous[i] >= 0 ? previous[i] : i;
        int to = next >= 0 && next < n ? next : i;
        layout->angle[i] = (float)(DEGREES * atan2(layout->y[to] - layout->y[from],
                                                   layout->x[to] - layout->x[from]));
        if (topo->branches > 0) {
            /* Plusieurs prédécesseurs au raccordement : la tangente de la topologie fait foi. */
            layout->angle[i] = (float)(-DEGREES * topo->cells[i].angle);
        }
    }
}

static unsigned char mix(unsigned char a, unsigned char b, float u) {
    return (unsigned char)lroundf((float)a + ((float)b - (float)a) * u);
}

LayoutColor layout_speed_color(int v, int v_max) {
    assert(v_max >= 1 && v >= 0 && v <= v_max);

    /* Une seule teinte, luminosité croissante : lisible en cas de daltonisme. Le foncé pour les
       véhicules arrêtés : un bouchon ressort. */
    static const LayoutColor dark = {0x0e, 0x3d, 0x7e};
    static const LayoutColor middle = {0x25, 0x7d, 0xe0};
    static const LayoutColor light = {0x84, 0xb9, 0xf3};
    float u = 2.0f * (float)v / (float)v_max;
    LayoutColor a = u <= 1.0f ? dark : middle;
    LayoutColor b = u <= 1.0f ? middle : light;
    if (u > 1.0f) {
        u -= 1.0f;
    }
    LayoutColor color = {mix(a.r, b.r, u), mix(a.g, b.g, u), mix(a.b, b.b, u)};
    return color;
}
