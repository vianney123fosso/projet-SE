/* Rôle : reproduction du SVG de la maquette (fond, véhicules et piétons ; positions données par layout.c).
 * Décisions : D33, D41.
 * Invariants : raylib confinée à l'affichage ; ordre de dessin du SVG.
 * Fonctions clés : scene_background, scene_car, scene_foreground.
 */
#include "scene.h"
#include "prim.h"
#include "rlgl.h"
#include <math.h>

#define COUNT(a) ((int)(sizeof(a) / sizeof *(a)))

#define SIDEWALK RGB(0xC8C4B8)
#define ROAD     RGB(0x53575C)
#define MARK     RGB(0xF1F1EC)
#define BODY_A   RGB(0xE9ECEE)
#define BODY_B   RGB(0x2E3338)
#define BODY_C   RGB(0x9BA3AA)
#define BODY_D   RGB(0x8E2F35)
#define BODY_E   RGB(0x3E5C7E)
#define BODY_F   RGB(0xC9CDD1)
#undef RED
#define RED      RGB(0xB3261E)

static void push(float x, float y, float degrees, float scale) {
    rlPushMatrix();
    rlTranslatef(x, y, 0);
    rlRotatef(degrees, 0, 0, 1);
    rlScalef(scale, scale, 1);
}

static void polygon(const float *xy, int points, Color color) {
    Path path = {0};
    for (int i = 0; i < points; i++) {
        path_add(&path, xy[2 * i], xy[2 * i + 1]);
    }
    fill_path(&path, color);
}

/* <g id="car">. */
static void car_shape(Color body) {
    static const float windscreen[] = {5, -10, 13, -8, 13, 8, 5, 10};
    static const float rear[] = {-15, -9, -10, -8, -10, 8, -15, 9};
    const Color glass = RGB(0x1C2A36), light = RGB(0xFFF3B0);
    fill_round_rect(-19, -7, 48, 24, 9, Fade(BLACK, 0.25f));
    fill_round_rect(-23, -12, 46, 24, 9, body);
    polygon(windscreen, 4, glass);
    polygon(rear, 4, glass);
    fill_rect(-9, -10, 13, 2, glass);
    fill_rect(-9, 8, 13, 2, glass);
    fill_rect(20, -9, 3, 4, light);
    fill_rect(20, 5, 3, 4, light);
}

static void brake_lights(void) {
    fill_rect(-23, -9, 4, 5, RGB(0xFF3B30));
    fill_rect(-23, 4, 4, 5, RGB(0xFF3B30));
}

static void taxi_shape(void) {
    car_shape(RGB(0xE8B21C));
    fill_rect(-5, -4, 7, 8, RGB(0x222222));
}

static void tree_shape(void) {
    const Color dark = RGB(0x3F6B35), mid = RGB(0x5C8A46);
    fill_ellipse(18, 20, 38, 32, Fade(RGB(0x1F2D16), 0.25f));
    fill_circle(0, 0, 30, dark);
    fill_circle(20, -14, 19, dark);
    fill_circle(-22, 10, 20, dark);
    fill_circle(8, 23, 18, dark);
    fill_circle(-8, -10, 17, mid);
    fill_circle(13, 4, 13, mid);
    fill_circle(-12, -15, 7, RGB(0x7BA65A));
}

static void ground(void) {
    fill_rect(0, 0, 1500, 1000, RGB(0x8DA468));
    const Color clearing = Fade(RGB(0xA89B73), 0.45f);
    fill_ellipse(300, 200, 130, 48, clearing);
    fill_ellipse(1200, 820, 150, 55, clearing);
    fill_ellipse(1150, 130, 80, 36, clearing);
    fill_ellipse(260, 820, 95, 42, clearing);
}

/* Branches et anneau, à la largeur et à la couleur données. */
static void arms(float width, Color color) {
    stroke_line(0, 500, 460, 500, width, 0, 0, color);
    stroke_line(1040, 500, 1500, 500, width, 0, 0, color);
    stroke_line(750, 0, 750, 210, width, 0, 0, color);
    stroke_line(750, 790, 750, 1000, width, 0, 0, color);
}

/* Les quatre raccords courbes, images du premier par symétrie. */
static void corners(bool filled) {
    for (int i = 0; i < 4; i++) {
        float sx = i & 1 ? -1 : 1, sy = i & 2 ? -1 : 1;
        float ox = i & 1 ? 1500 : 0, oy = i & 2 ? 1000 : 0;
        Path path = {0};
        path_add(&path, ox + sx * 858, oy + sy * 120);
        path_cubic(&path, (Vector2){ox + sx * 858, oy + sy * 260},
                   (Vector2){ox + sx * 990, oy + sy * 392},
                   (Vector2){ox + sx * 1130, oy + sy * 392});
        if (filled) {
            path_add(&path, ox + sx * 858, oy + sy * 392);
            fill_path(&path, ROAD);
        } else {
            stroke_path(&path, false, 56, 0, 0, SIDEWALK);
        }
    }
}

static void markings(void) {
    static const float lanes[][4] = {
        {0, 446, 390, 446}, {0, 554, 390, 554}, {1110, 446, 1500, 446}, {1110, 554, 1500, 554},
        {696, 0, 696, 140}, {804, 0, 804, 140}, {696, 860, 696, 1000}, {804, 860, 804, 1000},
    };
    for (int i = 0; i < COUNT(lanes); i++) {
        stroke_line(lanes[i][0], lanes[i][1], lanes[i][2], lanes[i][3], 3, 24, 18, MARK);
    }
    stroke_circle(750, 500, 216, 3, 22, 16, MARK);
    stroke_circle(750, 500, 285, 7, 6, 10, MARK);

    static const float islands[4][10] = {
        {742, 0, 758, 0, 758, 130, 750, 175, 742, 130},
        {742, 1000, 758, 1000, 758, 870, 750, 825, 742, 870},
        {0, 492, 380, 492, 425, 500, 380, 508, 0, 508},
        {1500, 492, 1120, 492, 1075, 500, 1120, 508, 1500, 508},
    };
    for (int i = 0; i < 4; i++) {
        Path path = {0};
        for (int k = 0; k < 5; k++) {
            path_add(&path, islands[i][2 * k], islands[i][2 * k + 1]);
        }
        fill_path(&path, SIDEWALK);
        stroke_path(&path, true, 4, 0, 0, MARK);
    }

    stroke_line(642, 162, 858, 162, 34, 9, 9, MARK);
    stroke_line(642, 838, 858, 838, 34, 9, 9, MARK);
    stroke_line(412, 392, 412, 608, 34, 9, 9, MARK);
    stroke_line(1088, 392, 1088, 608, 34, 9, 9, MARK);

    stroke_line(120, 527, 175, 527, 6, 0, 0, MARK);
    stroke_line(175, 527, 162, 518, 6, 0, 0, MARK);
    stroke_line(175, 527, 162, 536, 6, 0, 0, MARK);
    stroke_line(1380, 473, 1325, 473, 6, 0, 0, MARK);
    stroke_line(1325, 473, 1338, 464, 6, 0, 0, MARK);
    stroke_line(1325, 473, 1338, 482, 6, 0, 0, MARK);
}

static void central_island(void) {
    fill_circle(750, 500, 146, SIDEWALK);
    fill_circle(750, 500, 136, RGB(0x78975A));
    static const float radius[3] = {13, 16, 19};
    const Color shrub[3] = {RGB(0x4C7A3D), RGB(0x6B9450), RGB(0x3E6634)};
    for (int i = 0; i < 15; i++) {
        push(750, 500, 24.0f * i, 1);
        fill_circle(0, -84, radius[i % 3], shrub[i % 3]);
        rlPopMatrix();
    }
    fill_circle(750, 500, 66, RGB(0xB9A57E));
    stroke_circle(750, 500, 55, 11, 40, 3.2f, RGB(0xE4DCC8));

    fill_ellipse(772, 524, 60, 50, Fade(RGB(0x1F2D16), 0.3f));
    static const float ends[3][2] = {{712, 478}, {790, 470}, {757, 546}};
    const Color wood = RGB(0x6B4A2E);
    fill_circle(750, 500, 4, wood);
    for (int i = 0; i < 3; i++) {
        stroke_line(750, 500, ends[i][0], ends[i][1], 8, 0, 0, wood);
        fill_circle(ends[i][0], ends[i][1], 4, wood);
    }
    static const float foliage[][4] = {   /* x, y, r, ton */
        {750, 496, 38, 0}, {722, 480, 25, 0}, {782, 478, 27, 0}, {778, 520, 24, 0},
        {728, 522, 27, 0}, {737, 481, 22, 1}, {771, 497, 19, 1}, {744, 517, 15, 1},
        {731, 473, 10, 2}, {768, 485, 8, 2},
    };
    const Color tone[3] = {RGB(0x2F5A2C), RGB(0x4F8040), RGB(0x76A556)};
    for (int i = 0; i < COUNT(foliage); i++) {
        fill_circle(foliage[i][0], foliage[i][1], foliage[i][2], tone[(int)foliage[i][3]]);
    }
}

/* Couleur naturelle, stable par id. */
static Color body_color(long id) {
    const Color body[] = {BODY_A, BODY_B, BODY_C, BODY_D, BODY_E, BODY_F};
    return body[id % 6];
}

static void ambulance_shape(double time) {
    car_shape(RGB(0xF6F7F5));
    fill_rect(-23, -2, 46, 4, RED);
    fill_rect(-9, -7, 8, 14, RGB(0xF6F7F5));
    fill_rect(-7, -6, 4, 12, RED);
    fill_rect(-11, -2, 12, 4, RED);
    /* Gyrophare : bleu #1D6BFF et rouge #E62020 en alternance (~6 Hz). */
    bool blue = (long)(time * 6) % 2 == 0;
    const Color lamp = blue ? RGB(0x1D6BFF) : RGB(0xE62020);
    fill_circle(2, blue ? -5 : 5, 12, Fade(lamp, 0.35f));
    fill_rect(0, -9, 5, 8, blue ? RGB(0x1D6BFF) : RGB(0x26344F));
    fill_rect(0, 1, 5, 8, blue ? RGB(0x4F2A2A) : RGB(0xE62020));
}

void scene_car(const Pose *pose, const ObsVehicle *car, double time) {
    VehState state = obs_veh_state(car);
    rlPushMatrix();
    rlTranslatef(pose->x, pose->y, 0);
    rlRotatef(pose->angle, 0, 0, 1);
    rlScalef(pose->length / CAR_LENGTH, pose->width / CAR_WIDTH, 1);
    if (state == VEH_ST_FAMINE) {
        fill_round_rect(-27, -16, 54, 32, 12, Fade(RGB(0xD97706), 0.45f));
    }
    if (car->flags & OBS_VEH_AMBULANCE) {
        ambulance_shape(time);
    } else if (car->id % 11 == 0) {
        taxi_shape();
    } else {
        car_shape(body_color((long)car->id));
    }
    if (state != VEH_ST_FLUID) {
        brake_lights();
    }
    if ((car->flags & OBS_VEH_YIELDING) && ((long)(time * 6) % 2 == 0)) {
        fill_rect(18, 9, 5, 4, RGB(0xF59E0B));
        fill_rect(-22, 9, 5, 4, RGB(0xF59E0B));
    }
    if (state == VEH_ST_FAMINE) {
        stroke_round_rect(-26, -15, 52, 30, 11, 5, RGB(0xB86E00));
    }
    rlPopMatrix();
}

void scene_pedestrian(float x, float y, int rank) {
    const Color shirt[4] = {RGB(0xB4472F), RGB(0x24456B), RGB(0x2B2B2B), RGB(0xD9A23A)};
    fill_ellipse(x + 6, y + 7, 8, 4, Fade(BLACK, 0.2f));
    fill_circle(x, y, 7, shirt[rank % 4]);
    fill_circle(x, y, 3.5f, RGB(0x6B4430));
}

/* rows > 0 : route ; les arbres trop près d'une rangée ne sont pas dessinés. */
static void trees(int rows) {
    static const float tree[][4] = {   /* x, y, angle, échelle */
        {90, 80, 270, 1.5f},    {220, 150, 100, 1},    {380, 70, 140, 1.2f},
        {520, 180, 40, 0.9f},   {130, 300, 190, 1.1f}, {330, 290, 150, 1.4f},
        {560, 60, 320, 1},      {960, 70, 240, 1.3f},  {1110, 180, 210, 1},
        {1290, 90, 30, 1.5f},   {1420, 250, 220, 1.1f}, {990, 240, 90, 0.8f},
        {1210, 310, 190, 1.2f}, {80, 720, 200, 1.2f},  {260, 690, 20, 1},
        {420, 820, 60, 1.5f},   {150, 900, 330, 1.3f}, {560, 930, 320, 1},
        {510, 700, 330, 0.9f},  {960, 930, 240, 1.2f}, {1090, 720, 70, 1.4f},
        {1280, 860, 320, 1},    {1400, 710, 80, 1.3f}, {1180, 940, 340, 1},
        {555, 262, 240, 0.7f},  {945, 735, 215, 0.7f},
    };
    for (int i = 0; i < COUNT(tree); i++) {
        bool hidden = false;
        for (int r = 0; r < rows; r++) {
            hidden |= fabsf(tree[i][1] - layout_row_y(r, rows)) < 108 + 46 * tree[i][3];
        }
        if (hidden) {
            continue;
        }
        push(tree[i][0], tree[i][1], tree[i][2], tree[i][3]);
        tree_shape();
        rlPopMatrix();
    }
}

/* Route repliée : une bande par rangée, circulation vers la droite. */
static void road(const ObsTopology *topo) {
    int rows, per_row;
    layout_road(topo, &rows, &per_row);
    float width = 80.0f * (float)topo->lanes;
    for (int r = 0; r < rows; r++) {
        float y = layout_row_y(r, rows);
        stroke_line(0, y, 1500, y, width + 56, 0, 0, SIDEWALK);
        stroke_line(0, y, 1500, y, width, 0, 0, ROAD);
        if (topo->lanes == 2) {
            stroke_line(0, y, 1500, y, 3, 24, 18, MARK);
        }
        for (int lane = 0; lane < topo->lanes; lane++) {
            float ly = y + (topo->lanes == 2 ? 40.0f - 80.0f * (float)lane : 0);
            stroke_line(150, ly, 205, ly, 6, 0, 0, MARK);
            stroke_line(205, ly, 192, ly - 9, 6, 0, 0, MARK);
            stroke_line(205, ly, 192, ly + 9, 6, 0, 0, MARK);
        }
        int last = (r + 1) * per_row - 1, length = topo->cell_count / topo->lanes;
        text_draw(TextFormat("cases %d à %d", r * per_row, last < length ? last : length - 1), 20,
                  y - width / 2 - 46, 22, false, RGB(0x1D2226));
    }
}

static void loop(const ObsTopology *topo) {
    float inner = LOOP_RADIUS - 50.0f * (float)(topo->lanes - 1);
    fill_circle(750, 500, LOOP_RADIUS + 58, SIDEWALK);
    fill_circle(750, 500, LOOP_RADIUS + 30, ROAD);
    fill_circle(750, 500, inner - 30, SIDEWALK);
    fill_circle(750, 500, inner - 38, RGB(0x78975A));
    if (topo->lanes == 2) {
        stroke_circle(750, 500, LOOP_RADIUS - 25, 3, 22, 16, MARK);
    }
}

void scene_background(const ObsTopology *topo) {
    ground();
    if (topo->branches == 0) {
        topo->ring ? loop(topo) : road(topo);
        return;
    }
    arms(272, SIDEWALK);
    fill_circle(750, 500, 318, SIDEWALK);
    corners(false);
    arms(216, ROAD);
    fill_circle(750, 500, 290, ROAD);
    corners(true);
    markings();
    central_island();
}

void scene_foreground(const ObsTopology *topo) {
    int rows = 0, per_row;
    if (topo->branches == 0 && !topo->ring) {
        layout_road(topo, &rows, &per_row);
    }
    if (!topo->ring) {
        trees(rows);
    }
}
