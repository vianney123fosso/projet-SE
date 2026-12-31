/* Rôle : dessin de la route et du panneau.
 * Décisions : D33, D35, D41.
 * Invariants : ne modifie pas les observations.
 * Fonctions clés : draw_*.
 */
#include "draw.h"
#include "modele/pietons.h"
#include "modele/giratoire.h"
#include "raylib.h"
#include <inttypes.h>
#include <math.h>
#include <stdio.h>

#define MARGIN 40.0f
#define HEADER 160.0f    /* hauteur réservée au texte du haut */
#define PANEL_WIDTH 300.0f
#define PANEL_TOP 80.0f
#define PANEL_HEIGHT 130.0f
#define FOOTER 130.0f    /* légende, position, commandes */
#define THICKNESS_MIN 14.0f
#define GRAPHS_HEIGHT 180.0f
#define GRAPH_POINTS 200  /* observations tracées */
#define ROW 25.0f         /* ligne du tableau de bord */
#define LANE_WIDTH 24.0f  /* route à 2 voies : épaisseur d'une voie, lisible sur une longue route */
#define DIGIT_SCALE_MIN 16.0f   /* en dessous, le chiffre de la vitesse ne se lit plus */

static const Color SURFACE = {255, 255, 255, 255};
static const Color CELL = {233, 235, 238, 255};
static const Color INK = {28, 30, 33, 255};
static const Color INK_SOFT = {95, 99, 106, 255};
static const Color WARNING = {176, 62, 0, 255};
/* Hors de la palette bleue des vitesses : ambulance et véhicule rangé. */
static const Color AMBULANCE = {200, 32, 32, 255};
static const Color YIELDING = {232, 140, 0, 255};
static const Color ASPHALT = {88, 92, 98, 255};
static const Color MARKING = {245, 245, 240, 255};
static const Color ISLAND = {186, 201, 168, 255};
/* Piétons : contraste avec la chaussée et avec la palette bleue des véhicules. */
static const Color PEDESTRIAN = {255, 176, 0, 255};
static const Color BADGE = {200, 32, 32, 255};

/* Police liée dans l'exécutable (makefile) : visu se lance de n'importe quel dossier. */
extern const unsigned char _binary_DejaVuSans_ttf_start[];
extern const unsigned char _binary_DejaVuSans_ttf_end[];

static Font large, small;

static Font load_font(int size) {
    int count = 0;
    int *codepoints = LoadCodepoints(
        " !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz"
        "{|}~àâäçéèêëîïôöùûüÀÂÇÉÈÊËÎÏÔÙÛÜœŒ«»—…·→←−°αβγ", &count);
    Font font = LoadFontFromMemory(".ttf", _binary_DejaVuSans_ttf_start,
                                   (int)(_binary_DejaVuSans_ttf_end - _binary_DejaVuSans_ttf_start),
                                   size, codepoints, count);
    UnloadCodepoints(codepoints);
    return font;
}

void draw_open(void) {
    large = load_font(30);
    small = load_font(18);
}

void draw_close(void) {
    UnloadFont(large);
    UnloadFont(small);
}

static float text(Font font, const char *value, float x, float y, Color color) {
    DrawTextEx(font, value, (Vector2){x, y}, (float)font.baseSize, 0, color);
    return MeasureTextEx(font, value, (float)font.baseSize, 0).x;
}

static void text_right(Font font, const char *value, float right, float y, Color color) {
    text(font, value, right - MeasureTextEx(font, value, (float)font.baseSize, 0).x, y, color);
}

static Color speed_color(int v, int v_max) {
    LayoutColor c = layout_speed_color(v, v_max);
    return (Color){c.r, c.g, c.b, 255};
}

/* Encre lisible sur le fond donné. */
static Color ink_on(Color fill) {
    float luminance = 0.299f * fill.r + 0.587f * fill.g + 0.114f * fill.b;
    return luminance > 110.0f ? INK : SURFACE;
}

static void cell_rectangle(const Layout *layout, int cell, float length, float thickness, Color color) {
    Rectangle rectangle = {layout->x[cell], layout->y[cell], length, thickness};
    DrawRectanglePro(rectangle, (Vector2){length / 2, thickness / 2}, layout->angle[cell], color);
}

/* Trait centré en (x, y), orienté selon angle (degrés). */
static void stroke(float x, float y, float angle, float length, float width, Color color) {
    DrawRectanglePro((Rectangle){x, y, length, width}, (Vector2){length / 2, width / 2}, angle,
                     color);
}

/* Trait à égale distance des cellules a et b : marquage entre deux files. */
static void between(const Layout *layout, int a, int b, float length, float width) {
    stroke((layout->x[a] + layout->x[b]) / 2, (layout->y[a] + layout->y[b]) / 2, layout->angle[a],
           length, width, MARKING);
}

/* Flèche discrète dans le sens de circulation de la cellule c. */
static void arrow(const Layout *layout, int c) {
    float a = layout->angle[c] * DEG2RAD, s = layout->scale * 0.35f;
    float x = layout->x[c], y = layout->y[c], dx = cosf(a), dy = sinf(a);
    Color color = {255, 255, 255, 150};
    Vector2 tip = {x + dx * s, y + dy * s};
    Vector2 left = {x - dx * s + dy * s * 0.8f, y - dy * s - dx * s * 0.8f};
    Vector2 right = {x - dx * s - dy * s * 0.8f, y - dy * s + dx * s * 0.8f};
    DrawTriangle(tip, left, right, color);
}

/* Chaussée, îlot et marquage du giratoire, placés d'après les cellules de la topologie. */
static void draw_roundabout(const Layout *layout) {
    float scale = layout->scale, cx = 0, cy = 0;
    for (int i = 0; i < GIR_RING; i++) {
        cx += layout->x[gir_ring_cell(0, i)] / GIR_RING;
        cy += layout->y[gir_ring_cell(0, i)] / GIR_RING;
    }
    Vector2 centre = {cx, cy};
    float outer = hypotf(layout->x[0] - cx, layout->y[0] - cy);
    float inner = hypotf(layout->x[gir_ring_cell(1, 0)] - cx, layout->y[gir_ring_cell(1, 0)] - cy);

    for (int k = 0; k < GIR_BRANCHES; k++) {
        int in = gir_entry_cell(2 * k, 0), out = gir_exit_cell(2 * k, BRANCH_LEN_OUT - 1);
        float ax = (layout->x[in] + layout->x[out]) / 2 - cx;
        float ay = (layout->y[in] + layout->y[out]) / 2 - cy;
        float length = hypotf(ax, ay) + scale / 2 - outer;
        float half = hypotf(layout->x[in] - layout->x[out], layout->y[in] - layout->y[out]) / 2 +
                     0.7f * scale;
        float angle = atan2f(ay, ax);
        stroke(cx + cosf(angle) * (outer + length / 2), cy + sinf(angle) * (outer + length / 2),
               angle * RAD2DEG, length, 2 * half, ASPHALT);
    }
    DrawRing(centre, inner - 0.7f * scale, outer + 0.7f * scale, 0, 360, 120, ASPHALT);
    DrawCircleV(centre, inner - 1.2f * scale, ISLAND);

    for (int i = 0; i < GIR_RING; i += 2) {
        between(layout, gir_ring_cell(0, i), gir_ring_cell(1, i), 0.7f * scale, 1.5f);
    }
    for (int k = 0; k < GIR_BRANCHES; k++) {
        for (int i = 0; i < BRANCH_LEN_IN; i++) {
            if (i % 2 == 0) {
                between(layout, gir_entry_cell(2 * k, i), gir_entry_cell(2 * k + 1, i),
                        0.8f * scale, 1.5f);
            }
        }
        for (int i = 0; i < BRANCH_LEN_OUT; i++) {
            if (i % 2 == 0) {
                between(layout, gir_exit_cell(2 * k, i), gir_exit_cell(2 * k + 1, i), 0.8f * scale,
                        1.5f);
            }
            /* Axe de la branche, continu : entre les deux sens. */
            between(layout, gir_entry_cell(2 * k + 1, BRANCH_LEN_IN - 1 - i),
                    gir_exit_cell(2 * k + 1, i), scale + 1, 2.0f);
        }
        for (int lane = 0; lane < 2; lane++) {
            arrow(layout, gir_entry_cell(2 * k + lane, 8));
            arrow(layout, gir_exit_cell(2 * k + lane, 11));
            arrow(layout, gir_ring_cell(lane, k * GIR_S + 6));
        }
    }
}

/* Centre de la moitié side de la branche k, et direction vers son bord de chaussée. */
static void half_geometry(const Layout *layout, int k, int side, Vector2 *centre, Vector2 *out) {
    int a = ped_cell(k, side, 0), b = ped_cell(k, side, 1);
    *centre = (Vector2){(layout->x[a] + layout->x[b]) / 2, (layout->y[a] + layout->y[b]) / 2};
    float dx = layout->x[a] - layout->x[b], dy = layout->y[a] - layout->y[b];
    float length = hypotf(dx, dy);
    *out = (Vector2){dx / length, dy / length};   /* voie 0 : la plus éloignée de l'axe */
}

/* Passages P_k : bandes blanches dans le sens de la chaussée, sur les deux moitiés (R20). */
static void draw_crosswalks(const Layout *layout) {
    float scale = layout->scale;
    for (int k = 0; k < GIR_BRANCHES; k++) {
        for (int side = 0; side < 2; side++) {
            Vector2 c, out;
            half_geometry(layout, k, side, &c, &out);
            int a = ped_cell(k, side, 0), b = ped_cell(k, side, 1);
            float half = hypotf(layout->x[a] - layout->x[b], layout->y[a] - layout->y[b]) / 2 +
                         0.55f * scale;
            for (float d = -half; d <= half; d += 0.42f * scale) {
                stroke(c.x + out.x * d, c.y + out.y * d, layout->angle[a], 1.1f * scale,
                       0.2f * scale, MARKING);
            }
        }
    }
}

static void walker(Vector2 p, float radius) {
    DrawCircleV(p, radius + 1.5f, INK);
    DrawCircleV(p, radius, PEDESTRIAN);
}

/* Piétons en traversée (sur la moitié occupée) et en attente (trottoir du côté de départ). */
static void draw_walkers(const Layout *layout, const Observation *obs) {
    float scale = layout->scale, radius = fmaxf(3.0f, 0.28f * scale);
    for (int f = 0; f < PED_FLOWS; f++) {
        int k = ped_branch(f);
        Vector2 c, out;
        if (obs->ped_half[f] > 0) {
            half_geometry(layout, k, ped_side(f, obs->ped_half[f]), &c, &out);
            int shown = obs->ped_wave[f] > 4 ? 4 : obs->ped_wave[f];
            float along = layout->angle[ped_cell(k, PED_SIDE_E, 0)] * DEG2RAD;
            float shift = (f % 2 == 0 ? 0.3f : -0.3f) * scale;
            for (int i = 0; i < shown; i++) {
                float d = ((float)i - (float)(shown - 1) / 2) * 0.65f * scale;
                walker((Vector2){c.x + out.x * d + cosf(along) * shift,
                                 c.y + out.y * d + sinf(along) * shift}, radius);
            }
        }
        if (obs->ped_queue[f] > 0) {
            half_geometry(layout, k, ped_side(f, 1), &c, &out);
            Vector2 p = {c.x + out.x * 2.6f * scale, c.y + out.y * 2.6f * scale};
            walker(p, radius * 1.2f);
            const char *count = TextFormat("%d", (int)obs->ped_queue[f]);
            text(small, count, p.x + out.x * 14 - 5, p.y + out.y * 14 - 9, INK);
        }
    }
}

/* Ambulance : rouge, liseré et croix blancs, quelle que soit la topologie. */
static void draw_vehicle(const Layout *layout, const ObsVehicle *car, int v_max, float length,
                         float thickness, bool outlined) {
    bool ambulance = car->flags & OBS_VEH_AMBULANCE;
    Color fill = ambulance ? AMBULANCE
                 : car->flags & OBS_VEH_YIELDING ? YIELDING
                                                 : speed_color(car->v, v_max);
    float x = layout->x[car->cell], y = layout->y[car->cell], angle = layout->angle[car->cell];
    if (outlined || ambulance) {
        stroke(x, y, angle, length + 3, thickness + 3, MARKING);
    }
    stroke(x, y, angle, length, thickness, fill);
    if (ambulance) {
        float arm = 0.7f * (length < thickness ? length : thickness);
        stroke(x, y, 0, arm, arm / 3, MARKING);
        stroke(x, y, 90, arm, arm / 3, MARKING);
    } else if (layout->scale >= DIGIT_SCALE_MIN) {
        const char *digit = TextFormat("%" PRId32, car->v);
        Vector2 size = MeasureTextEx(small, digit, (float)small.baseSize, 0);
        text(small, digit, x - size.x / 2, y - size.y / 2, ink_on(fill));
    }
}

static void draw_road(const View *view, LayoutArea area) {
    /* Route à deux voies : marge à gauche pour le nom des voies. */
    bool two_lanes = view->topo->lanes > 1 && !view->topo->ring && view->topo->branches == 0;
    if (two_lanes) {
        area.x += 60;
        area.width -= 60;
    }
    Layout layout;
    layout_init(&layout, view->topo, area);
    float scale = layout.scale;
    /* Un intervalle entre cases voisines, tant qu'il reste de la place pour le voir. */
    float length = scale >= 6.0f ? scale - 2.0f : scale;
    /* Au giratoire, les files sont voisines : pas d'épaisseur minimale. */
    float thickness = length > THICKNESS_MIN || view->topo->branches > 0 ? length : THICKNESS_MIN;

    if (two_lanes) {
        /* Écarte la voie 1 pour que les deux voies ne se recouvrent pas. */
        thickness = thickness > LANE_WIDTH ? thickness : LANE_WIDTH;
        for (int c = 0; c < view->topo->cell_count; c++) {
            layout.y[c] += (float)view->topo->cells[c].lane * (thickness + 2 - scale);
        }
    }
    bool roundabout = view->topo->branches > 0;
    if (roundabout) {
        draw_roundabout(&layout);
        draw_crosswalks(&layout);
    } else {
        for (int c = 0; c < view->topo->cell_count; c++) {
            cell_rectangle(&layout, c, length, thickness, CELL);
        }
    }
    if (view->obs == NULL) {
        return;
    }
    for (int k = 0; k < view->obs->count; k++) {
        draw_vehicle(&layout, &view->obs->vehicles[k], view->topo->v_max, length, thickness,
                     roundabout);
    }
    if (roundabout) {
        draw_walkers(&layout, view->obs);
    }
    if (two_lanes) {
        int per_lane = view->topo->cell_count / view->topo->lanes;
        float bottom = layout.y[0];
        for (int lane = 0; lane < view->topo->lanes; lane++) {
            float y = layout.y[lane * per_lane];
            bottom = y > bottom ? y : bottom;
            text_right(small, TextFormat("voie %d", lane), layout.x[0] - length / 2 - 10, y - 9,
                       INK_SOFT);
        }
        float y = bottom + thickness / 2 + 8;
        text(small, "0 →", layout.x[0] - length / 2, y, INK_SOFT);
        text_right(small, TextFormat("%d", per_lane - 1), layout.x[per_lane - 1] + length / 2, y,
                   INK_SOFT);
    } else if (!view->topo->ring && view->topo->branches == 0) {
        int last = view->topo->cell_count - 1;
        float y = layout.y[0] + thickness / 2 + 8;
        text(small, "case 0 →", layout.x[0] - length / 2, y, INK_SOFT);
        text_right(small, TextFormat("case %d", last), layout.x[last] + length / 2, y, INK_SOFT);
    }
}

static void draw_header(const View *view, float width) {
    const Observation *obs = view->obs;
    const Timeline *timeline = view->timeline;

    float x = MARGIN;
    if (obs != NULL) {
        x += text(large, TextFormat("t = %" PRId64, obs->t), x, 24, INK) + 24;
        const char *state = timeline->playing ? "lecture" : "en pause";
        x += text(small, TextFormat("%s · %d pas/s", state, timeline_speed(timeline)), x, 34, INK_SOFT) + 24;
    }
    if (view->notice != NULL) {
        text(small, view->notice, x, 34, view->warning ? WARNING : INK);
    }
    text_right(small, view->title, width - MARGIN, 24, INK);
    int frame = (int)(10.0 * view->frame_ms + 0.5), work = (int)(10.0 * view->work_ms + 0.5);
    text_right(small, TextFormat("image : %d,%d ms, dont dessin %d,%d ms", frame / 10, frame % 10,
                                 work / 10, work % 10),
               width - MARGIN, 48, INK_SOFT);

    if (obs == NULL) {
        return;
    }
    text(small, TextFormat("%s de %d cases   ·   véhicules : %d   ·   processus véhicules : %d",
                           view->topo->branches > 0 ? "giratoire"
                           : view->topo->ring       ? "anneau"
                                                    : "route", view->topo->cell_count, obs->active,
                           obs->processes),
         MARGIN, 80, INK);
    /* Sur l'anneau, ni arrivée, ni file, ni sortie (D29). */
    const char *counters =
        view->topo->ring
            ? TextFormat("passages : %" PRId64, obs->passages)
            : TextFormat("file : %d   ·   arrivées : %" PRId64 "   ·   entrées : %" PRId64
                         "   ·   sorties : %" PRId64 "   ·   perdues : %" PRId64,
                         obs->queue, obs->arrivals, obs->entries, obs->exits, obs->lost);
    text(small, counters, MARGIN, 106, INK);

    /* Résumé toujours visible, tableau de bord replié ou non. */
    Metrics m;
    metrics_at(view->source, view->timeline->current, &m);
    if (view->topo->branches == 0) {
        text(small, TextFormat("débit : %.2f sortie/pas   ·   pertes : %.0f %%   ·   %s : %.0f %%"
                               "   ·   à l'arrêt : %ld",
                               m.exit_rate, 100 * m.loss_ratio, view->topo->ring ? "anneau" : "route",
                               100 * m.occupancy, m.stopped),
             MARGIN, 132, INK_SOFT);
        return;
    }
    x = MARGIN;
    x += text(small, TextFormat("int : %d/%d · ext : %d/%d", (int)obs->ring_int, GIR_RING,
                                (int)obs->ring_ext, GIR_RING), x, 132, INK) + 12;
    if (obs->inner_cycle) {
        DrawRectangleRec((Rectangle){x, 129, 104, 24}, BADGE);
        text(small, "CYCLE INT", x + 6, 132, SURFACE);
        x += 116;
    }
    /* Gardes actives pendant le pas affiché. */
    static const struct {
        int bit;
        const char *name;
    } guards[] = {{OBS_SW_RING_PRIORITY, "prio"}, {OBS_SW_GUARANTEE, "G1+G2"},
                  {OBS_SW_TOLERANT, "tol"}, {OBS_SW_ANTIFAMINE, "AF"}, {OBS_SW_C3, "C3"}};
    char list[64] = "";
    size_t used = 0;
    for (size_t k = 0; k < sizeof guards / sizeof guards[0]; k++) {
        if (obs->switches & guards[k].bit) {
            used += (size_t)snprintf(list + used, sizeof list - used, " %s", guards[k].name);
        }
    }
    text(small, TextFormat("gardes :%s   ·   débit : %.2f   ·   pertes : %.0f %%   ·   à l'arrêt : %ld",
                           used > 0 ? list : " aucune (témoin)", m.exit_rate, 100 * m.loss_ratio,
                           m.stopped), x, 132, INK_SOFT);
}

/* Panneau à droite : état de la simulation, remplissage du tampon, bouton d'arrêt. */
static Rectangle stop_button(void) {
    float x = (float)GetScreenWidth() - MARGIN - PANEL_WIDTH;
    return (Rectangle){x, PANEL_TOP + 88, PANEL_WIDTH, 32};
}

bool draw_stop_clicked(void) {
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
           CheckCollisionPointRec(GetMousePosition(), stop_button());
}

static void draw_panel(const Panel *panel) {
    Rectangle button = stop_button();
    float x = button.x, right = button.x + button.width;

    text(small, TextFormat("simulation (pid %ld)", panel->pid), x, PANEL_TOP, INK_SOFT);
    text(small, panel->state, x, PANEL_TOP + 22, panel->alert ? WARNING : INK);

    text(small, "tampon", x, PANEL_TOP + 48, INK_SOFT);
    text_right(small, TextFormat("%ld / %ld observations", panel->lead, panel->slots), right,
               PANEL_TOP + 48, INK);
    DrawRectangleRec((Rectangle){x, PANEL_TOP + 72, button.width, 6}, CELL);
    float filled = (float)panel->lead / (float)panel->slots;
    DrawRectangleRec((Rectangle){x, PANEL_TOP + 72, button.width * filled, 6}, INK_SOFT);

    const char *label = panel->stop_sent ? "arrêt demandé" : "Arrêter la simulation";
    float width = MeasureTextEx(small, label, (float)small.baseSize, 0).x;
    Color ink = panel->can_stop ? INK : INK_SOFT;
    if (panel->can_stop) {
        bool over = CheckCollisionPointRec(GetMousePosition(), button);
        DrawRectangleRec(button, over ? CELL : SURFACE);
        DrawRectangleLinesEx(button, 1.5f, INK);
    } else {
        DrawRectangleRec(button, CELL);
    }
    text(small, label, button.x + (button.width - width) / 2, button.y + 7, ink);
}

static bool button(Rectangle r, const char *label, bool active) {
    bool over = active && CheckCollisionPointRec(GetMousePosition(), r);
    DrawRectangleRec(r, over || !active ? CELL : SURFACE);
    DrawRectangleLinesEx(r, 1.0f, active ? INK : INK_SOFT);
    float width = MeasureTextEx(small, label, (float)small.baseSize, 0).x;
    text(small, label, r.x + (r.width - width) / 2, r.y + (r.height - (float)small.baseSize) / 2,
         active ? INK : INK_SOFT);
    return over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

/* Réglages : boutons en direct avec canal de commande, sinon lecture seule. */
static void draw_settings(const View *view, float x, float y, Action *action) {
    static const struct {
        int type;
        const char *label, *on, *off;
    } rows[] = {{CMD_SET_ALPHA, "α (arrivées)", NULL, NULL},
                {CMD_SET_P, "p (freinage)", NULL, NULL},
                {CMD_SET_GAMMA, "γ (ambulances)", NULL, NULL},
                {CMD_SET_QMAX, "Q_max (file)", NULL, NULL},
                {CMD_SET_RING_PRIORITY, "priorité anneau", "ON", "OFF"},
                {CMD_SET_EXIT_LAP, "sortie occupée", "tour", "attente"},
                {CMD_SET_FOLD_LAP, "rabattement", "ON", "OFF"},
                {CMD_SET_BETA, "β (piétons)", NULL, NULL},
                {CMD_SET_GARANTIE, "garantie G1+G2", "ON", "OFF"},
                {CMD_SET_TOLERANTE, "tolérante", "ON", "OFF"},
                {CMD_SET_ANTIFAMINE, "anti-famine", "ON", "OFF"},
                {CMD_SET_REGLE_C3, "règle C3", "ON", "OFF"}};
    bool live = view->source->live && view->source->cmd_fd >= 0 && !view->source->ended;

    text(small, live ? "Réglages en direct" : "Réglages (lecture seule)", x, y, INK_SOFT);
    y += 26;
    for (size_t k = 0; k < sizeof rows / sizeof rows[0]; k++) {
        if (!controls_available(view->topo, rows[k].type)) {
            continue;
        }
        double value = controls_value(view->controls, view->latest, rows[k].type);
        text(small, rows[k].label, x, y + 3, INK);
        Rectangle minus = {x + 160, y, 28, 24}, plus = {x + PANEL_WIDTH - 28, y, 28, 24};
        if (rows[k].on != NULL) {
            Rectangle toggle = {x + 160, y, PANEL_WIDTH - 160, 24};
            if (button(toggle, value >= 0.5 ? rows[k].on : rows[k].off, live)) {
                *action = (Action){rows[k].type, 1};
            }
        } else {
            const char *shown = rows[k].type == CMD_SET_QMAX ? TextFormat("%.0f", value)
                                                             : TextFormat("%.2f", value);
            float width = MeasureTextEx(small, shown, (float)small.baseSize, 0).x;
            text(small, shown, x + 160 + 70 - width / 2, y + 3, INK);
            if (live && button(minus, "−", true)) {
                *action = (Action){rows[k].type, -1};
            }
            if (live && button(plus, "+", true)) {
                *action = (Action){rows[k].type, 1};
            }
        }
        y += ROW;
    }
    const char *fixed = view->topo->branches > 0
                            ? TextFormat("Fixes : n = %d, N = %d, L = %d", GIR_BRANCHES, GIR_RING,
                                         BRANCH_LEN_IN)
                            : TextFormat("Fixes : L = %d, k = %d",
                                         view->topo->cell_count / view->topo->lanes,
                                         view->topo->lanes);
    text(small, fixed, x, y + 4, INK_SOFT);
    if (view->topo->branches > 0 && view->obs != NULL) {
        int waiting = 0, crossing = 0;
        for (int f = 0; f < PED_FLOWS; f++) {
            waiting += view->obs->ped_queue[f];
            crossing += view->obs->ped_wave[f];
        }
        text(small, TextFormat("piétons : %d en file, %d en traversée", waiting, crossing), x,
             y + 26, INK);
        text(small, TextFormat("traversés %" PRId64 " · perdus %" PRId64, view->obs->ped_crossed,
                               view->obs->ped_lost), x, y + 48, INK_SOFT);
    }
}

typedef struct {
    const char *title, *format;
    double value[GRAPH_POINTS];
    double other[GRAPH_POINTS];   /* seconde courbe, si two */
    bool two;
} Series;

/* first, last : t de la première et de la dernière observation tracées. */
static void plot(const Series *series, int count, long first, long last, Rectangle r) {
    DrawRectangleLinesEx(r, 1.0f, CELL);
    double min = series->value[0], max = series->value[0];
    for (int i = 0; i < count; i++) {
        min = fmin(min, series->value[i]);
        max = fmax(max, series->value[i]);
        if (series->two) {
            min = fmin(min, series->other[i]);
            max = fmax(max, series->other[i]);
        }
    }
    text(small, series->title, r.x + 6, r.y + 4, INK_SOFT);
    text_right(small, TextFormat(series->format, series->value[count - 1]), r.x + r.width - 6,
               r.y + 4, INK);
    char low[32], high[32];
    snprintf(low, sizeof low, series->format, min);
    snprintf(high, sizeof high, series->format, max);
    text(small, TextFormat("min %s · max %s", low, high), r.x + 6, r.y + 24, INK_SOFT);
    text(small, TextFormat("t = %ld à %ld", first, last), r.x + 6, r.y + r.height - 20, INK_SOFT);
    float top = r.y + 48, height = r.height - 72;
    for (int curve = 0; curve < (series->two ? 2 : 1); curve++) {
        const double *v = curve == 0 ? series->value : series->other;
        Color color = curve == 0 ? speed_color(1, 2) : PEDESTRIAN;
        for (int i = 1; i < count && max > 0.0; i++) {
            Vector2 a = {r.x + r.width * (float)(i - 1) / (GRAPH_POINTS - 1),
                         top + height * (1.0f - (float)(v[i - 1] / max))};
            Vector2 b = {r.x + r.width * (float)i / (GRAPH_POINTS - 1),
                         top + height * (1.0f - (float)(v[i] / max))};
            DrawLineEx(a, b, 2.0f, color);
        }
    }
}

/* Courbes des GRAPH_POINTS observations gardées qui finissent à l'observation affichée. */
static void draw_graphs(const View *view, Rectangle band) {
    static Series series[4] = {{.title = "sorties / pas", .format = "%.2f"},
                               {.format = "%.0f"},
                               {.format = "%.0f"},
                               {.title = "vitesse moyenne", .format = "%.1f"}};
    bool roundabout = view->topo->branches > 0;
    long last = view->timeline->current;
    long first = last - GRAPH_POINTS + 1 > view->source->first ? last - GRAPH_POINTS + 1
                                                               : view->source->first;
    Metrics m = {0};
    int count = 0;
    for (long i = first; i <= last; i++, count++) {
        metrics_at(view->source, i, &m);
        series[0].value[count] = m.exit_rate;
        series[1].value[count] = 100 * (roundabout ? m.occ_int : m.occupancy);
        series[1].other[count] = 100 * m.occ_ext;
        series[2].value[count] = (double)m.queue;
        series[3].value[count] = m.speed;
    }
    series[1].two = roundabout;
    series[1].title = roundabout ? "occup. % : int, ext" : "occupation (%)";
    static char queue_title[48];
    snprintf(queue_title, sizeof queue_title, "file (pertes : %ld)", m.lost);
    series[2].title = queue_title;
    DrawRectangleRec(band, SURFACE);
    float width = (band.width - 30) / 4;
    long t_first = (long)source_peek(view->source, first)->t;
    long t_last = (long)source_peek(view->source, last)->t;
    for (int k = 0; k < 4; k++) {
        plot(&series[k], count, t_first, t_last,
             (Rectangle){band.x + (float)k * (width + 10), band.y, width, band.height});
    }
}

static void draw_footer(const View *view, float width, float height) {
    const Timeline *timeline = view->timeline;
    float y = height - FOOTER + 10;

    float x = MARGIN;
    x += text(small, "vitesse :", x, y, INK_SOFT) + 12;
    for (int v = 0; v <= view->topo->v_max; v++) {
        Color fill = speed_color(v, view->topo->v_max);
        DrawRectangleRec((Rectangle){x, y - 2, 26, 22}, fill);
        const char *digit = TextFormat("%d", v);
        text(small, digit, x + 13 - MeasureTextEx(small, digit, (float)small.baseSize, 0).x / 2, y,
             ink_on(fill));
        x += 28;
    }
    x += 10 + text(small, "cases par pas (0 : arrêté)", x + 10, y, INK_SOFT) + 20;
    if (view->topo->lanes > 1 && view->topo->branches == 0) {
        DrawRectangleRec((Rectangle){x, y - 2, 22, 22}, AMBULANCE);
        x += 28 + text(small, "ambulance", x + 28, y, INK_SOFT) + 16;
        DrawRectangleRec((Rectangle){x, y - 2, 22, 22}, YIELDING);
        text(small, "rangé", x + 28, y, INK_SOFT);
    }

    /* Position dans l'enregistrement ; en direct, parmi les observations gardées. */
    float bar_y = y + 40, bar_width = width - 2 * MARGIN;
    DrawRectangleRec((Rectangle){MARGIN, bar_y, bar_width, 4}, CELL);
    if (timeline->count - timeline->first > 1) {
        float done = (float)(timeline->current - timeline->first) /
                     (float)(timeline->count - 1 - timeline->first);
        DrawRectangleRec((Rectangle){MARGIN, bar_y, bar_width * done, 4}, INK_SOFT);
    }
    const char *position = TextFormat("observation %ld / %ld",
                                      timeline->count > 0 ? timeline->current + 1 : 0, timeline->count);
    if (view->panel != NULL) {
        position = TextFormat("observation %ld / %ld lues (%ld gardées)",
                              timeline->count > 0 ? timeline->current + 1 : 0, timeline->count,
                              timeline->count - timeline->first);
    }
    text_right(small, position, width - MARGIN, y, INK_SOFT);

    const char *help = "Espace : lecture ou pause   ·   ← → : un pas   ·   + − : vitesse   ·   "
                       "Début, Fin   ·   D : tableau de bord   ·   H : graphes   ·   F12   ·   Échap";
    text(small, view->message != NULL ? view->message : help, MARGIN, bar_y + 22, INK_SOFT);
}

Action draw_view(const View *view) {
    float width = (float)GetScreenWidth(), height = (float)GetScreenHeight();
    Action action = {0, 0};
    ClearBackground(SURFACE);
    bool ready = view->obs != NULL;
    bool dashboard = view->dashboard && ready;
    float graphs = view->graphs && ready ? GRAPHS_HEIGHT : 0;
    float column = dashboard ? PANEL_WIDTH + 20 : 0;
    LayoutArea area = {MARGIN, HEADER, width - 2 * MARGIN - column,
                       height - HEADER - FOOTER - graphs};
    draw_road(view, area);
    draw_header(view, width);
    float x = width - MARGIN - PANEL_WIDTH;
    if (dashboard) {
        if (view->panel != NULL) {
            draw_panel(view->panel);
        }
        draw_settings(view, x, view->panel != NULL ? PANEL_TOP + PANEL_HEIGHT : PANEL_TOP, &action);
    }
    if (ready) {
        float buttons = view->dashboard ? x - 250 : width - MARGIN - 240;
        if (button((Rectangle){buttons, 20, 130, 26},
                   view->dashboard ? "Replier (D)" : "Déplier (D)", true)) {
            action = (Action){ACTION_DASHBOARD, 0};
        }
        if (button((Rectangle){buttons + 140, 20, 100, 26}, "Graphes (H)", true)) {
            action = (Action){ACTION_GRAPHS, 0};
        }
    }
    if (graphs > 0) {
        draw_graphs(view, (Rectangle){MARGIN, height - FOOTER - graphs, width - 2 * MARGIN - column,
                                      graphs - 6});
    }
    draw_footer(view, width, height);
    return action;
}
