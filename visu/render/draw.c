/* Rôle : dessin de la route et du panneau.
 * Décisions : D33, D35, D41.
 * Invariants : ne modifie pas les observations.
 * Fonctions clés : draw_*.
 */
#include "draw.h"
#include "raylib.h"
#include <inttypes.h>

#define MARGIN 40.0f
#define HEADER 150.0f    /* hauteur réservée au texte du haut */
#define PANEL_WIDTH 300.0f
#define PANEL_TOP 80.0f
#define PANEL_HEIGHT 130.0f
#define FOOTER 130.0f    /* légende, position, commandes */
#define THICKNESS_MIN 14.0f
#define DIGIT_SCALE_MIN 16.0f   /* en dessous, le chiffre de la vitesse ne se lit plus */

static const Color SURFACE = {255, 255, 255, 255};
static const Color CELL = {233, 235, 238, 255};
static const Color INK = {28, 30, 33, 255};
static const Color INK_SOFT = {95, 99, 106, 255};
static const Color WARNING = {176, 62, 0, 255};
/* Hors de la palette bleue des vitesses : ambulance et véhicule rangé. */
static const Color AMBULANCE = {200, 32, 32, 255};
static const Color YIELDING = {232, 140, 0, 255};

/* Police liée dans l'exécutable (makefile) : visu se lance de n'importe quel dossier. */
extern const unsigned char _binary_DejaVuSans_ttf_start[];
extern const unsigned char _binary_DejaVuSans_ttf_end[];

static Font large, small;

static Font load_font(int size) {
    int count = 0;
    int *codepoints = LoadCodepoints(
        " !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz"
        "{|}~àâäçéèêëîïôöùûüÀÂÇÉÈÊËÎÏÔÙÛÜœŒ«»—…·→←−°", &count);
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

    for (int c = 0; c < view->topo->cell_count; c++) {
        cell_rectangle(&layout, c, length, thickness, CELL);
    }
    if (view->obs == NULL) {
        return;
    }
    for (int k = 0; k < view->obs->count; k++) {
        const ObsVehicle *car = &view->obs->vehicles[k];
        Color fill = car->flags & OBS_VEH_AMBULANCE ? AMBULANCE
                     : car->flags & OBS_VEH_YIELDING ? YIELDING
                                                     : speed_color(car->v, view->topo->v_max);
        cell_rectangle(&layout, car->cell, length, thickness, fill);
        if (scale >= DIGIT_SCALE_MIN) {
            const char *digit = TextFormat("%" PRId32, car->v);
            Vector2 size = MeasureTextEx(small, digit, (float)small.baseSize, 0);
            text(small, digit, layout.x[car->cell] - size.x / 2, layout.y[car->cell] - size.y / 2,
                 ink_on(fill));
        }
    }
    /* Numéros des cases extrêmes : sens de circulation sur la route. */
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
                       "Début, Fin   ·   F12 : capture   ·   Échap : quitter";
    text(small, view->message != NULL ? view->message : help, MARGIN, bar_y + 22, INK_SOFT);
}

void draw_view(const View *view) {
    float width = (float)GetScreenWidth(), height = (float)GetScreenHeight();
    ClearBackground(SURFACE);
    float top = view->panel != NULL ? PANEL_TOP + PANEL_HEIGHT : HEADER;
    LayoutArea area = {MARGIN, top, width - 2 * MARGIN, height - top - FOOTER};
    draw_road(view, area);
    draw_header(view, width);
    if (view->panel != NULL) {
        draw_panel(view->panel);
    }
    draw_footer(view, width, height);
}
