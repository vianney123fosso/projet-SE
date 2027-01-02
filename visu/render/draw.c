/* Rôle : interface de docs/maquette/maquette-giratoire.html, branchée sur les observations.
 * Décisions : D33, D35, D41.
 * Invariants : raylib confinée à l'affichage ; positions en px CSS sur un canevas 1366 × 1067,
 *   mis à l'échelle de la fenêtre ; n'agit pas sur la simulation (renvoie des Action).
 * Fonctions clés : draw_view.
 */
#include "draw.h"
#include "prim.h"
#include "raylib.h"
#include "rlgl.h"
#include "scene.h"
#include "modele/giratoire.h"
#include "modele/pietons.h"
#include <math.h>
#include <stdio.h>

#define CANVAS_W 1366.0f
#define CANVAS_H 1067.0f
#define ASIDE_W  321.0f
#define CHART_SPAN 100       /* pas montrés par les courbes */

#define COUNT(a) ((int)(sizeof(a) / sizeof *(a)))

#define PAGE   RGB(0xEEF0ED)
#define ASIDE  RGB(0xF8F9F7)
#define INK    RGB(0x1D2226)
#define MUTED  RGB(0x56606A)
#define RULE   RGB(0xD5D9D4)
#define EDGE   RGB(0xB9BFB8)
#define STOP   RGB(0xB3261E)
#define FAMINE RGB(0xB86E00)

static float zoom = 1;
static Vector2 origin;
static int dragging;         /* CMD_SET_* du curseur tenu, 0 : aucun */
static Action action;        /* clic de l'image en cours */

void draw_open(void) {
    rlDisableBackfaceCulling();   /* polygones et symétries : sens des sommets quelconque */
    text_open();
}

void draw_close(void) {
    text_close();
}

static Vector2 pointer(void) {
    Vector2 m = GetMousePosition();
    return (Vector2){(m.x - origin.x) / zoom, (m.y - origin.y) / zoom};
}

static bool clicked(Rectangle r) {
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(pointer(), r);
}

static void click(Rectangle r, ActionType type, int arg, double value) {
    if (clicked(r)) {
        action = (Action){type, arg, value};
    }
}

/* Bouton de la maquette : 44 px de haut, coins de 6 px, bordure de 1 px. */
static void button(Rectangle r, const char *label, Color fill, Color border, Color ink) {
    fill_round_rect(r.x, r.y, r.width, r.height, 6, fill);
    stroke_round_rect(r.x + 0.5f, r.y + 0.5f, r.width - 1, r.height - 1, 5.5f, 1, border);
    text_draw(label, r.x + (r.width - text_width(label, 15, false)) / 2, r.y + r.height / 2, 15,
              false, ink);
}

static Rectangle fit_button(float x, float y, const char *label, bool active) {
    Rectangle r = {x, y, text_width(label, 15, false) + 30, 44};
    button(r, label, active ? INK : WHITE, active ? INK : EDGE, active ? WHITE : INK);
    return r;
}

/* Onglet du scénario en vigueur, ou -1. */
static int active_tab(const View *view) {
    const ObsTopology *topo = &view->source->topo;
    if (topo->branches > 0) {
        return view->latest != NULL ? preset_match(view->controls, view->latest) : -1;
    }
    return !topo->ring && topo->lanes == 2 ? 3 : -1;
}

static void tabs(const View *view) {
    static const char *const label[] = {
        "1. Fluide (G1+G2+AF)", "2. Saturation / Famine", "3. Interblocage 40/40 (Témoin)",
        "4. Route 2 voies + Ambulance",
    };
    int active = active_tab(view);
    float x = 20;
    for (int i = 0; i < COUNT(label); i++) {
        bool on = i == active;
        float w = text_width(label[i], 15, on) + 20;
        text_draw(label[i], x + 10, on ? 28 : 30, 15, on, on ? INK : MUTED);
        if (on) {
            fill_rect(x, 49, w, 3, INK);
        }
        click((Rectangle){x, 8, w, 44}, ACTION_SCENARIO, i, 0);
        x += w;
    }
    fill_rect(0, 60, CANVAS_W, 1, RULE);
}

static void toolbar(const View *view) {
    const float y = 71;
    float x = 20;
    bool playing = view->timeline->playing;
    Rectangle r = fit_button(x, y, playing ? "Pause (Espace)" : "Lecture (Espace)", playing);
    click(r, ACTION_PLAY, 0, 0);
    x += r.width + 8;
    const ActionType steps[] = {ACTION_PREVIOUS, ACTION_NEXT, ACTION_SLOWER};
    const char *const arrows[] = {"←", "→", "−"};
    for (int i = 0; i < 3; i++) {
        r = fit_button(x, y, arrows[i], false);
        click(r, steps[i], 0, 0);
        x += r.width + 8;
    }
    x += text_draw(TextFormat("%d pas par seconde", timeline_speed(view->timeline)), x, y + 22, 15,
                   false, INK) + 8;
    click(fit_button(x, y, "+", false), ACTION_FASTER, 0, 0);

    float right = CANVAS_W - 20;
    const char *const label[] = {"Paramètres (D)", "Graphes (H)", "Calque SE (X)"};
    const bool active[] = {view->dashboard, view->graphs, view->se_layer};
    const ActionType type[] = {ACTION_DASHBOARD, ACTION_GRAPHS, ACTION_SE};
    for (int i = 0; i < 3; i++) {
        float w = text_width(label[i], 15, false) + 30;
        click(fit_button(right - w, y, label[i], active[i]), type[i], 0, 0);
        right -= w + 8;
    }
}

/* Véhicules par voie (anneau ou route). */
static void lane_counts(const View *view, int *lanes) {
    const ObsTopology *topo = &view->source->topo;
    lanes[0] = lanes[1] = 0;
    if (topo->branches > 0) {
        lanes[0] = view->obs->ring_ext;

        lanes[1] = view->obs->ring_int;
        return;
    }
    for (int k = 0; k < view->obs->count; k++) {
        lanes[topo->cells[view->obs->vehicles[k].cell].lane & 1]++;
    }
}

static unsigned deadlocked_lanes(const View *view);

static void state_header(const View *view, float main_w) {
    const ObsTopology *topo = &view->source->topo;
    const Observation *obs = view->obs;
    char phrase[160] = "En attente de la simulation";
    const char *label[3] = {NULL, NULL, NULL};
    char value[3][64];
    int blocks = 0;
    if (obs != NULL) {
        dashboard_phrase(topo, obs, phrase, sizeof phrase);
        int lanes[2];
        lane_counts(view, lanes);
        int length = topo->branches > 0 ? GIR_RING : topo->cell_count / topo->lanes;
        if (topo->lanes == 2) {
            label[0] = topo->branches > 0 ? "Voie intérieure" : "Voie gauche";
            label[1] = topo->branches > 0 ? "Voie extérieure" : "Voie droite";
            snprintf(value[0], sizeof value[0], "%d / %d", lanes[1], length);
            snprintf(value[1], sizeof value[1], "%d / %d", lanes[0], length);
            blocks = 2;
        } else {
            label[0] = topo->ring ? "Sur l’anneau" : "Sur la route";
            snprintf(value[0], sizeof value[0], "%d / %d", lanes[0], length);
            blocks = 1;
        }
        label[blocks] = "En attente";
        if (topo->branches > 0) {
            int walking = 0;
            for (int f = 0; f < PED_FLOWS; f++) {
                walking += obs->ped_queue[f];
            }
            snprintf(value[blocks], sizeof value[0], "%d véhicules, %d piétons", (int)obs->queue,
                     walking);
        } else {
            snprintf(value[blocks], sizeof value[0], "%d véhicules", (int)obs->queue);
        }
        blocks++;
    }
    float right = main_w - 20;
    for (int i = blocks - 1; i >= 0; i--) {
        float w = fmaxf(text_width(label[i], 13, false), text_width(value[i], 20, true));
        right -= w;
        text_draw(label[i], right, 151, 13, false, MUTED);
        text_draw(value[i], right, 173.5f, 20, true, INK);
        right -= 32;
    }
    const char *headline = view->headline != NULL ? view->headline : phrase;
    Color headline_color = INK;
    if (obs != NULL && view->headline == NULL) {
        bool inv = obs->amb_blocked > 0;
        bool has_famine = false;
        for (int k = 0; k < obs->count; k++) {
            if (obs_veh_state(&obs->vehicles[k]) == VEH_ST_FAMINE) {
                has_famine = true;
                break;
            }
        }
        if (inv) {
            headline = "Inversion de priorité : ambulance bloquée";
            headline_color = STOP;
        } else if (deadlocked_lanes(view) != 0) {
            headline_color = STOP;
        } else if (has_famine) {
            headline_color = FAMINE;
        }
    }
    int size = 28;
    while (size > 16 && text_width(headline, size, true) > right - 20) {
        size--;
    }
    text_draw(headline, 20, 148, size, true, headline_color);
    float x = 20;
    if (obs != NULL) {
        x += text_draw(TextFormat("Pas %lld", (long long)obs->t), x, 177, 15, false, MUTED);
    }
    if (view->notice != NULL) {
        text_draw(TextFormat("%s%s", obs != NULL ? " · " : "", view->notice), x, 177, 15, false,
                  view->warning ? STOP : MUTED);
    }
}

/* ---------- Scène ---------- */

static const ObsVehicle *find_vehicle(const Observation *obs, int64_t id) {
    int low = 0, high = obs->count - 1;
    while (low <= high) {
        int mid = (low + high) / 2;
        if (obs->vehicles[mid].id == id) {
            return &obs->vehicles[mid];
        }
        if (obs->vehicles[mid].id < id) {
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    return NULL;
}

/* Voies pleines et à l'arrêt : boucle surlignée, sous les véhicules. */
static unsigned deadlocked_lanes(const View *view) {
    unsigned lanes = 0;
    for (int k = 0; k < view->obs->count; k++) {
        const ObsVehicle *car = &view->obs->vehicles[k];
        if (obs_veh_state(car) == VEH_ST_DEADLOCK) {
            lanes |= 1u << view->source->topo.cells[car->cell].lane;
        }
    }
    return lanes;
}

/* Vrai si la case suivante porte aussi un véhicule en famine. */
static bool famine_ahead(const ObsTopology *topo, const Observation *obs, int cell) {
    int next = topo->cells[cell].next;
    for (int k = 0; next >= 0 && k < obs->count; k++) {
        if (obs->vehicles[k].cell == next) {
            return obs_veh_state(&obs->vehicles[k]) == VEH_ST_FAMINE;
        }
    }
    return false;
}

static void vehicles(const View *view) {
    const ObsTopology *topo = &view->source->topo;
    const Observation *obs = view->obs, *prev = view->u < 1.0f ? view->prev : NULL;
    float u = view->prev != NULL ? view->u : 1.0f;
    static Pose pose[MAX_VEHICLES];
    for (int k = 0; k < obs->count; k++) {
        const ObsVehicle *car = &obs->vehicles[k];
        const ObsVehicle *old = prev != NULL ? find_vehicle(prev, car->id) : NULL;
        if (prev == NULL) {
            layout_cell(topo, car->cell, &pose[k]);
        } else {
            layout_vehicle(topo, old, car, u, &pose[k]);
        }
        scene_car(&pose[k], car, view->time);
        if ((car->flags & OBS_VEH_AMBULANCE) && car->v <= 1 && obs->amb_blocked > 0) {
            stroke_circle(pose[k].x, pose[k].y, 26, 3, 0, 0, STOP);
        }
    }
    /* Sortis pendant ce pas : ils roulent jusqu'au bout avant de disparaître. */
    for (int k = 0; prev != NULL && k < prev->count; k++) {
        if (find_vehicle(obs, prev->vehicles[k].id) == NULL) {
            Pose gone;
            layout_vehicle(topo, &prev->vehicles[k], NULL, u, &gone);
            scene_car(&gone, &prev->vehicles[k], view->time);
        }
    }
    /* Nombre de pas d'attente, au-dessus de tous les véhicules : un seul par file, en tête, sinon
       les étiquettes masquent les voitures. */
    for (int k = 0; k < obs->count; k++) {
        const ObsVehicle *car = &obs->vehicles[k];
        if (obs_veh_state(car) == VEH_ST_FAMINE && !famine_ahead(topo, obs, car->cell)) {
            const char *wait = TextFormat("%d pas", (int)car->wait_steps);
            float w = text_width(wait, 14, true) + 12;
            fill_round_rect(pose[k].x - w / 2, pose[k].y - 10, w, 20, 8, FAMINE);
            text_draw(wait, pose[k].x - w / 2 + 6, pose[k].y, 14, true, WHITE);
        }
    }
}

/* Écart à l'axe d'une vague : d'un trottoir (±108) au milieu, puis à l'autre. */
static float wave_offset(const View *view, long index, int flow, int half) {
    const Source *source = view->source;
    /* Pas écoulés dans cette moitié : l'observation ne porte pas la minuterie. */
    long steps = 0, start = source_window_start(source, index, PED_WAVE_STEPS);
    while (index - steps - 1 >= start && source_peek(source, index - steps - 1)->ped_half[flow] == half) {
        steps++;
    }
    float progress = fminf(1.0f, (float)steps / PED_WAVE_STEPS);
    float side = flow % 2 == 0 ? -1.0f : 1.0f;   /* sens S vers E : départ côté sortie */
    return side * 108.0f * (half == 1 ? 1.0f - progress : -progress);
}

static void pedestrians(const View *view) {
    const Observation *obs = view->obs, *prev = view->prev;
    for (int f = 0; f < PED_FLOWS; f++) {
        int branch = ped_branch(f);
        float side = f % 2 == 0 ? -1.0f : 1.0f, x, y;
        for (int j = 0; j < obs->ped_queue[f] && j < 6; j++) {
            int column = j / 2;
            layout_branch(branch, CROSSWALK_D - 8 + 16.0f * (float)(j % 2),
                          side * (108.0f + 15.0f * (float)column), &x, &y);
            scene_pedestrian(x, y, f + j);
        }
        int now = obs->ped_half[f];
        int before = prev != NULL && view->u < 1.0f ? prev->ped_half[f] : now;
        if (now == 0 && before == 0) {
            continue;
        }
        long earlier = prev != NULL && view->u < 1.0f ? view->index - 1 : view->index;
        float from = before != 0 ? wave_offset(view, earlier, f, before) : side * 108.0f;
        /* Arrivée au trottoir d'en face, ou reprise (version tolérante) vers celui de départ. */
        float to = now != 0 ? wave_offset(view, view->index, f, now)
                            : before == 2 ? -side * 108.0f : side * 108.0f;
        float offset = from + (to - from) * (view->u < 1.0f ? view->u : 1.0f);
        int wave = now != 0 ? obs->ped_wave[f] : prev->ped_wave[f];
        for (int j = 0; j < wave && j < 4; j++) {
            layout_branch(branch, CROSSWALK_D - 11 + 7.0f * (float)j,
                          offset + (j % 2 ? 7.0f : -7.0f), &x, &y);
            scene_pedestrian(x, y, f + j);
        }
    }
}

/* Calque SE : sections critiques et processus, sur la même scène. */
static void se_layer(const View *view) {
    const ObsTopology *topo = &view->source->topo;
    const Observation *obs = view->obs;
    if (topo->branches > 0) {
        stroke_circle(750, 500, RING_R_OUTER, 44, 0, 0, Fade(RGB(0x3E5C7E), 0.22f));
        stroke_circle(750, 500, RING_R_INNER, 44, 0, 0, Fade(RGB(0x3E5C7E), 0.34f));
        for (int b = 0; b < GIR_BRANCHES; b++) {
            float x0, y0, x1, y1;
            for (int s = 0; s < 2; s++) {
                bool busy = false;
                for (int f = 2 * b; f < 2 * b + 2; f++) {
                    busy |= obs->ped_half[f] != 0 && ped_side(f, obs->ped_half[f]) == s;
                }
                float side = s == PED_SIDE_E ? 1.0f : -1.0f;
                layout_branch(b, CROSSWALK_D, side * 4, &x0, &y0);
                layout_branch(b, CROSSWALK_D, side * 78, &x1, &y1);
                stroke_line(x0, y0, x1, y1, 38, 0, 0,
                            Fade(busy ? STOP : RGB(0x3E5C7E), busy ? 0.55f : 0.25f));
            }
            /* Lignes d'entrée : ambre quand un véhicule y est arrêté. */
            for (int lane = 0; lane < 2; lane++) {
                int cell = gir_entry_cell(2 * b + lane, BRANCH_LEN_IN - 1);
                bool waiting = false;
                for (int k = 0; k < obs->count; k++) {
                    waiting |= obs->vehicles[k].cell == cell && obs->vehicles[k].v == 0;
                }
                float offset = lane == 0 ? FILE_FAR : FILE_NEAR;
                layout_branch(b, 208, offset - 17, &x0, &y0);
                layout_branch(b, 208, offset + 17, &x1, &y1);
                stroke_line(x0, y0, x1, y1, 7, 0, 0, waiting ? FAMINE : WHITE);
            }
        }
    }
}

static void se_text(const View *view) {
    const Observation *obs = view->obs;
    bool gir = view->source->topo.branches > 0;
    char line[3][128];
    if (obs->processes > 0) {
        snprintf(line[0], sizeof line[0], "Processus : %d véhicules%s", (int)obs->processes,
                 gir ? " + 8 flux piétons" : "");
    } else {
        snprintf(line[0], sizeof line[0], "Version séquentielle : aucun processus véhicule");
    }
    int lines = 1;
    if (gir) {
        bool g2 = (obs->switches & (OBS_SW_GUARANTEE | OBS_SW_TOLERANT)) != 0;
        snprintf(line[1], sizeof line[1], g2 ? "G2 : au plus %d véhicules par voie d’anneau"
                                             : "Sans G2 : une voie peut atteindre %d",
                 g2 ? GIR_RING - 1 : GIR_RING);
        snprintf(line[2], sizeof line[2], "Passage en rouge : moitié occupée par des piétons");
        lines = 3;
    }
    fill_round_rect(8, 199, 340, 8 + 19.0f * (float)lines, 6, Fade(WHITE, 0.92f));
    for (int i = 0; i < lines; i++) {
        text_draw(line[i], 16, 212 + 19.0f * (float)i, 13, false, INK);
    }
}

/* <svg preserveAspectRatio="xMidYMid slice"> dans un cadre de 700 px de haut ; la route, dont les
   rangées occupent toute la largeur, est montrée entière. */
static void scene(const View *view, float main_w) {
    const ObsTopology *topo = &view->source->topo;
    const Rectangle box = {0, 191, main_w, 700};
    bool gir = topo->branches > 0;
    float scale = gir ? fmaxf(box.width / 1500, box.height / 1000)
                      : fminf(box.width / 1500, box.height / 1000);
    float left = box.x + (box.width - 1500 * scale) / 2, top = box.y + (box.height - 1000 * scale) / 2;
    Rectangle clip = box;
    if (!gir) {
        fill_rect(box.x, box.y, box.width, box.height, RGB(0x8DA468));
        clip = (Rectangle){left, fmaxf(box.y, top), 1500 * scale, fminf(box.height, 1000 * scale)};
    }
    BeginScissorMode((int)(origin.x + clip.x * zoom), (int)(origin.y + clip.y * zoom),
                     (int)lroundf(clip.width * zoom), (int)lroundf(clip.height * zoom));
    rlPushMatrix();
    rlTranslatef(left, top, 0);
    rlScalef(scale, scale, 1);
    scene_background(topo);
    if (view->obs != NULL) {
        unsigned locked = deadlocked_lanes(view);
        const float radius[2] = {RING_R_OUTER, RING_R_INNER};
        for (int lane = 0; lane < 2; lane++) {
            if (locked & (1u << lane)) {
                stroke_circle(750, 500, radius[lane], 40, 0, 0, Fade(STOP, 0.55f));
            }
        }
        vehicles(view);
        if (gir) {
            pedestrians(view);
        }
    }
    scene_foreground(topo);
    if (view->obs != NULL) {
        unsigned locked = deadlocked_lanes(view);
        for (int lane = 0; lane < 2; lane++) {
            float r = lane == 0 ? RING_R_OUTER : RING_R_INNER;
            for (int i = 0; (locked & (1u << lane)) && i < 4; i++) {
                float x = 750 + r * cosf(PI / 4 + PI / 2 * i), y = 500 + r * sinf(PI / 4 + PI / 2 * i);
                fill_circle(x, y, 17, WHITE);
                text_draw("✕", x - text_width("✕", 26, true) / 2, y, 26, true, STOP);
            }
        }
        if (view->se_layer) {
            se_layer(view);
        }
    }
    rlPopMatrix();
    EndScissorMode();
    if (view->obs != NULL && view->se_layer) {
        se_text(view);
    }
}

static void legend(const View *view, float main_w) {
    const float y = 908;
    float x = 20;
    x += text_draw("Fluide : couleurs naturelles", x, y, 15, false, INK) + 20;
    x += text_draw("Ralenti : feux stop allumés", x, y, 15, false, INK) + 20;
    x += text_draw("○", x, y, 15, true, FAMINE);
    x += text_draw(" Famine (≥ 10 pas)", x, y, 15, false, INK) + 20;
    x += text_draw("✕", x, y, 15, true, STOP);
    x += text_draw(" Interblocage", x, y, 15, false, INK) + 20;
    if (view->message != NULL) {
        text_draw(view->message, 20, 893, 13, false, INK);
    }
    const char *last = "Piétons en attente : visibles aux passages";
    if (view->source->topo.branches > 0 && x + text_width(last, 15, false) < main_w) {
        text_draw(last, x, y, 15, false, MUTED);
    }
}

/* ---------- Paramètres ---------- */

static bool enabled(const View *view, int type) {
    return view->live && view->latest != NULL && controls_available(&view->source->topo, type);
}

static double setting(const View *view, int type) {
    return view->latest != NULL ? controls_value(view->controls, view->latest, type) : 0.0;
}

static void slider(const View *view, float x, float y, int type, const char *name,
                   const char *symbol, double min, double max, double step) {
    bool available = view->latest != NULL && controls_available(&view->source->topo, type);
    double current = setting(view, type);
    Color ink = available ? INK : MUTED;
    const char *value = !available ? "—"
                        : type == CMD_SET_QMAX ? TextFormat("%.0f", current)
                                               : TextFormat("%.2f", current);
    char french[16];
    snprintf(french, sizeof french, "%s", value);
    for (char *c = french; *c != '\0'; c++) {
        *c = *c == '.' ? ',' : *c;
    }
    float w = text_draw(name, x, y, 15, false, ink);
    text_draw(symbol, x + w, y, 15, false, MUTED);
    text_draw(french, x + 280 - text_width(french, 15, true), y, 15, true, ink);
    float fraction = available ? (float)fmin(1.0, fmax(0.0, (current - min) / (max - min))) : 0.0f;
    float track = y + 23, thumb = x + 10 + fraction * 262.5f;
    fill_round_rect(x + 3, track - 4, 277.5f, 8, 4, RGB(0xEFEFEF));
    stroke_round_rect(x + 3.5f, track - 3.5f, 276.5f, 7, 3.5f, 1, RGB(0xB2B2B2));
    fill_round_rect(x + 3, track - 4, thumb - x - 3, 8, 4, ink);
    fill_circle(thumb, track, 7.5f, ink);

    if (enabled(view, type) && clicked((Rectangle){x, track - 11, 280, 22})) {
        dragging = type;
    }
    if (dragging == type && enabled(view, type) && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        double f = fmin(1.0, fmax(0.0, (pointer().x - x - 10) / 262.5));
        double next = round((min + f * (max - min)) / step) * step;
        next = round(next * 100.0) / 100.0;
        if (fabs(next - current) > 1e-9) {
            action = (Action){ACTION_SET, type, next};
        }
    }
}

static void toggle(const View *view, float x, float y, int type, const char *name) {
    bool available = view->latest != NULL && controls_available(&view->source->topo, type);
    bool on = available && setting(view, type) >= 0.5;
    text_draw(name, x, y, 15, false, available ? INK : MUTED);
    const char *state = on ? "Oui" : "Non";
    float pill = x + 280 - 36;
    text_draw(state, pill - 8 - text_width(state, 13, false), y, 13, false, MUTED);
    fill_round_rect(pill, y - 10, 36, 20, 10, on ? INK : RGB(0x8A9096));
    fill_circle(pill + (on ? 26 : 10), y, 8, WHITE);
    fill_rect(x, y + 22, 280, 1, RULE);
    if (enabled(view, type)) {
        click((Rectangle){x, y - 22, 280, 44}, ACTION_SET, type, on ? 0 : 1);
    }
}

/* Les deux politiques s'excluent ; un second clic sur l'active les coupe toutes (témoin). */
static void policy(const View *view, Rectangle r, int type, const char *label) {
    bool available = view->latest != NULL && controls_available(&view->source->topo, type);
    bool on = available && setting(view, type) >= 0.5;
    button(r, label, on ? INK : WHITE, on ? INK : EDGE, on ? WHITE : available ? INK : MUTED);
    if (enabled(view, type)) {
        click(r, ACTION_SET, type, on ? 0 : 1);
    }
}

static void aside(const View *view) {
    const float left = CANVAS_W - ASIDE_W, x = left + 21;
    fill_rect(left, 125, ASIDE_W, 802, ASIDE);
    fill_rect(left, 125, 1, 802, RULE);
    text_draw("Paramètres", x, 147, 18, true, INK);
    slider(view, x, 178, CMD_SET_ALPHA, "Arrivées de véhicules ", "(α)", 0, 1, 0.05);
    slider(view, x, 232, CMD_SET_P, "Freinage aléatoire ", "(p)", 0, 1, 0.05);
    slider(view, x, 286, CMD_SET_BETA, "Flux de piétons ", "(β)", 0, 1, 0.05);
    slider(view, x, 340, CMD_SET_GAMMA, "Ambulances ", "(γ)", 0, 0.25, 0.01);
    slider(view, x, 394, CMD_SET_QMAX, "File maximale par voie ", "(Q_max)", 1, 30, 1);

    text_draw("Politique d’anneau", x, 452, 18, true, INK);
    policy(view, (Rectangle){x, 474, 140, 40}, CMD_SET_GARANTIE, "Garantie G1+G2");
    policy(view, (Rectangle){x + 140, 474, 140, 40}, CMD_SET_TOLERANTE, "Tolérante (ε, H)");

    text_draw("Arbitrage et priorités", x, 532, 18, true, INK);
    toggle(view, x, 560, CMD_SET_RING_PRIORITY, "Priorité anneau");
    toggle(view, x, 598, CMD_SET_EXIT_LAP, "Sortie : tour");
    toggle(view, x, 636, CMD_SET_FOLD_LAP, "Rabattement");
    toggle(view, x, 674, CMD_SET_ANTIFAMINE, "Anti-famine");
    toggle(view, x, 712, CMD_SET_REGLE_C3, "Règle C3 (piétons)");
    toggle(view, x, 750, CMD_SET_PRIO_AMB, "Priorité ambulance");

    const Observation *obs = view->latest != NULL ? view->latest : view->obs;
    if (obs != NULL) {
        bool inv = obs->amb_blocked > 0;
        text_draw(TextFormat("Ambulances : %lld sorties · moy. %.1f pas (%s)",
                             (long long)obs->amb_exits, obs->amb_avg_time,
                             inv ? "Inversion" : "Active"),
                  x, 792, 12, false, inv ? STOP : MUTED);
    }

    Rectangle inj = {x, 814, 280, 36};
    bool can_inj = view->live && enabled(view, CMD_INJECT_AMB);
    button(inj, "Injecter ambulance", WHITE, EDGE, can_inj ? INK : MUTED);
    if (can_inj) {
        click(inj, ACTION_SET, CMD_INJECT_AMB, 0);
    }

    Rectangle reset = {x, 858, 136, 40}, stop = {x + 144, 858, 136, 40};
    button(reset, "Réinitialiser", WHITE, EDGE, view->live ? INK : MUTED);
    button(stop, "Arrêter", WHITE, view->live ? STOP : EDGE, view->live ? STOP : MUTED);
    if (view->live) {
        click(reset, ACTION_RESET, 0, 0);
        click(stop, ACTION_STOP, 0, 0);
    }
}

/* ---------- Courbes ---------- */

typedef struct {
    float value[CHART_SPAN + 1];
    int count;
} Series;

static void chart(int index, const char *name, const char *value, const char *unit,
                  const Series *series, const Series *second, float max, const char *bounds,
                  const char *range) {
    const float cell = CANVAS_W / 4, x = index * cell, left = x + 15, width = cell - 29;
    const float top = 964.5f;
    fill_rect(x, 927, 1, 128, RULE);
    text_draw(name, left, 947, 15, false, INK);
    float uw = text_width(unit, 15, false);
    text_draw(unit, left + width - uw, 952, 15, false, INK);
    text_draw(value, left + width - uw - text_width(value, 20, true), 950.5f, 20, true, INK);
    stroke_line(left, top + 55, left + width, top + 55, 1, 0, 0, EDGE);
    const Series *all[2] = {series, second};
    for (int s = 0; s < 2 && all[s] != NULL; s++) {
        Path path = {0};
        for (int i = 0; i < all[s]->count; i++) {
            float v = fminf(1.0f, all[s]->value[i] / max);
            path_add(&path, left + (float)i * width / CHART_SPAN, top + 54 - 50 * v);
        }
        if (path.n > 1) {
            stroke_path(&path, false, 1.5f, s == 0 ? 0 : 5, s == 0 ? 0 : 3, s == 0 ? INK : MUTED);
        }
    }
    text_draw(bounds, left, 1036, 12, false, MUTED);
    text_draw(range, left + width - text_width(range, 12, false), 1036, 12, false, MUTED);
}

static void charts(const View *view) {
    fill_rect(0, 927, CANVAS_W, 1, RULE);
    const ObsTopology *topo = &view->source->topo;
    bool gir = topo->branches > 0;
    Series rate = {0}, occupancy = {0}, inner = {0}, queues = {0}, speed = {0};
    Metrics now = {0};
    float max_rate = 1, max_queue = 10;
    char range[64] = "";
    if (view->obs != NULL) {
        long from = source_window_start(view->source, view->index, CHART_SPAN);
        for (long i = from; i <= view->index; i++) {
            metrics_at(view->source, i, &now);
            int n = (int)(i - from);
            rate.value[n] = (float)now.exit_rate;
            occupancy.value[n] = (float)(100 * (gir ? now.occ_int : now.occupancy));
            inner.value[n] = (float)(100 * now.occ_ext);
            queues.value[n] = (float)now.queue;
            speed.value[n] = (float)now.speed;
            max_rate = fmaxf(max_rate, rate.value[n]);
            max_queue = fmaxf(max_queue, queues.value[n]);
        }
        rate.count = occupancy.count = inner.count = queues.count = speed.count =
            (int)(view->index - from) + 1;
        snprintf(range, sizeof range, "pas %lld à %lld",
                 (long long)source_peek(view->source, from)->t, (long long)view->obs->t);
    }
    max_rate = ceilf(max_rate);
    max_queue = 10 * ceilf(max_queue / 10);
    float max_speed = view->source->topo.v_max > 0 ? (float)view->source->topo.v_max : 5;
    char text[5][48];
    snprintf(text[0], sizeof text[0], "%.2f", now.exit_rate);
    if (gir) {
        snprintf(text[1], sizeof text[1], "%.0f / %.0f", 100 * now.occ_int, 100 * now.occ_ext);
    } else {
        snprintf(text[1], sizeof text[1], "%.0f", 100 * now.occupancy);
    }
    snprintf(text[2], sizeof text[2], "%ld", now.queue);
    snprintf(text[3], sizeof text[3], "%.1f", now.speed);
    for (int k = 0; k < 4; k++) {
        for (char *c = text[k]; *c != '\0'; c++) {
            *c = *c == '.' ? ',' : *c;
        }
    }
    chart(0, "Débit", text[0], " sorties/pas", &rate, NULL, max_rate,
          TextFormat("0 à %.0f", max_rate), range);
    chart(1, "Occupation", text[1], gir ? " % int / ext" : " %", &occupancy, gir ? &inner : NULL,
          100, gir ? "0 à 100 · ext en tirets" : "0 à 100", range);
    chart(2, "Files d’attente", text[2], " véhicules", &queues, NULL, max_queue,
          TextFormat("0 à %.0f", max_queue), range);
    chart(3, "Vitesse moyenne", text[3], " cellules/pas", &speed, NULL, max_speed,
          TextFormat("0 à %.0f", max_speed), range);
}

Action draw_view(const View *view) {
    zoom = fminf(GetScreenWidth() / CANVAS_W, GetScreenHeight() / CANVAS_H);
    origin = (Vector2){floorf((GetScreenWidth() - CANVAS_W * zoom) / 2), 0};
    text_set_zoom(zoom);
    action = (Action){ACTION_NONE, 0, 0};
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        dragging = 0;
    }

    ClearBackground(PAGE);
    rlPushMatrix();
    rlTranslatef(origin.x, origin.y, 0);
    rlScalef(zoom, zoom, 1);
    float main_w = view->dashboard ? CANVAS_W - ASIDE_W : CANVAS_W;
    tabs(view);
    toolbar(view);
    state_header(view, main_w);
    scene(view, main_w);
    legend(view, main_w);
    if (view->dashboard) {
        aside(view);
    }
    if (view->graphs) {
        charts(view);
    }
    rlPopMatrix();
    return action;
}
