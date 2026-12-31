/* Rôle : primitives de dessin et texte Overpass (repli DejaVu pour les glyphes absents).
 * Décisions : D33, D41.
 * Invariants : raylib confinée à l'affichage.
 * Fonctions clés : fill_path, stroke_path, text_draw.
 */
#include "prim.h"
#include "rlgl.h"
#include <math.h>
#include <stdio.h>

extern const unsigned char _binary_DejaVuSans_ttf_start[];
extern const unsigned char _binary_DejaVuSans_ttf_end[];

void path_add(Path *path, float x, float y) {
    if (path->n < PATH_MAX_POINTS) {
        path->p[path->n++] = (Vector2){x, y};
    }
}

void path_cubic(Path *path, Vector2 c1, Vector2 c2, Vector2 end) {
    Vector2 a = path->p[path->n - 1];
    for (int i = 1; i <= 32; i++) {
        float t = i / 32.0f, u = 1 - t;
        float k0 = u * u * u, k1 = 3 * u * u * t, k2 = 3 * u * t * t, k3 = t * t * t;
        path_add(path, k0 * a.x + k1 * c1.x + k2 * c2.x + k3 * end.x,
                 k0 * a.y + k1 * c1.y + k2 * c2.y + k3 * end.y);
    }
}

void path_ellipse(Path *path, float cx, float cy, float rx, float ry) {
    int steps = (int)fminf(PATH_MAX_POINTS, fmaxf(24, 2 * fmaxf(rx, ry)));
    for (int i = 0; i < steps; i++) {
        float a = 2 * PI * i / steps;   /* depuis 3 h, sens horaire à l'écran, comme en SVG */
        path_add(path, cx + rx * cosf(a), cy + ry * sinf(a));
    }
}

void path_round_rect(Path *path, float x, float y, float w, float h, float r) {
    const float cx[4] = {x + w - r, x + r, x + r, x + w - r};
    const float cy[4] = {y + h - r, y + h - r, y + r, y + r};
    for (int c = 0; c < 4; c++) {
        for (int i = 0; i <= 8; i++) {
            float a = PI / 2 * (c + i / 8.0f);
            path_add(path, cx[c] + r * cosf(a), cy[c] + r * sinf(a));
        }
    }
}

static void triangle(Vector2 a, Vector2 b, Vector2 c, Color color) {
    rlCheckRenderBatchLimit(3);
    rlBegin(RL_TRIANGLES);
    rlColor4ub(color.r, color.g, color.b, color.a);
    rlVertex2f(a.x, a.y);
    rlVertex2f(b.x, b.y);
    rlVertex2f(c.x, c.y);
    rlEnd();
}

static float cross(Vector2 o, Vector2 a, Vector2 b) {
    return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
}

/* Découpage en oreilles. */
void fill_path(const Path *path, Color color) {
    int index[PATH_MAX_POINTS], n = path->n;
    float area = 0;
    for (int i = 0; i < n; i++) {
        index[i] = i;
        area += cross((Vector2){0, 0}, path->p[i], path->p[(i + 1) % n]);
    }
    float sign = area < 0 ? -1.0f : 1.0f;
    int i = 0, misses = 0;
    while (n > 3 && misses < n) {
        Vector2 a = path->p[index[(i + n - 1) % n]], b = path->p[index[i % n]],
                c = path->p[index[(i + 1) % n]];
        bool ear = sign * cross(a, b, c) >= 0;
        for (int k = 0; ear && k < n - 3; k++) {
            Vector2 q = path->p[index[(i + 2 + k) % n]];
            ear = !(sign * cross(a, b, q) > 0 && sign * cross(b, c, q) > 0 &&
                    sign * cross(c, a, q) > 0);
        }
        if (ear) {
            triangle(a, b, c, color);
            for (int k = i % n; k < n - 1; k++) {
                index[k] = index[k + 1];
            }
            n--;
            misses = 0;
        } else {
            i++;
            misses++;
        }
        i %= n;
    }
    if (n >= 3) {
        triangle(path->p[index[0]], path->p[index[1]], path->p[index[2]], color);
    }
}

static Vector2 normal(Vector2 a, Vector2 b, float half) {
    float dx = b.x - a.x, dy = b.y - a.y, length = hypotf(dx, dy);
    if (length <= 0) {
        return (Vector2){0, 0};
    }
    return (Vector2){-dy / length * half, dx / length * half};
}

static void segment(Vector2 a, Vector2 b, float half, Color color) {
    Vector2 m = normal(a, b, half);
    Vector2 a1 = {a.x + m.x, a.y + m.y}, a2 = {a.x - m.x, a.y - m.y};
    Vector2 b1 = {b.x + m.x, b.y + m.y}, b2 = {b.x - m.x, b.y - m.y};
    triangle(a1, a2, b2, color);
    triangle(a1, b2, b1, color);
}

static void join(Vector2 a, Vector2 p, Vector2 b, float half, Color color) {
    Vector2 m = normal(a, p, half), n = normal(p, b, half);
    float side = cross(a, p, b) > 0 ? -1.0f : 1.0f;   /* côté extérieur du virage */
    Vector2 u = {p.x + side * m.x, p.y + side * m.y}, v = {p.x + side * n.x, p.y + side * n.y};
    float dot = (m.x * n.x + m.y * n.y) / (half * half);
    if (1 + dot > 0.125f) {   /* onglet ≤ 4 fois la demi-largeur */
        Vector2 tip = {p.x + side * (m.x + n.x) / (1 + dot), p.y + side * (m.y + n.y) / (1 + dot)};
        triangle(p, u, tip, color);
        triangle(p, tip, v, color);
    } else {
        triangle(p, u, v, color);
    }
}

void stroke_path(const Path *path, bool closed, float width, float on, float off, Color color) {
    int n = path->n, segments = closed ? n : n - 1;
    float half = width / 2, phase = 0;
    for (int i = 0; i < segments; i++) {
        Vector2 a = path->p[i], b = path->p[(i + 1) % n];
        float length = hypotf(b.x - a.x, b.y - a.y);
        if (on <= 0) {
            segment(a, b, half, color);
            if (closed || i + 1 < segments) {
                join(a, b, path->p[(i + 2) % n], half, color);
            }
            continue;
        }
        for (float d = 0; d < length - 0.001f;) {
            float r = fmodf(phase, on + off);
            bool drawn = r < on - 0.001f;
            float step = fminf((drawn ? on : on + off) - r, length - d);
            step = fmaxf(step, 0.01f);
            if (drawn) {
                float t0 = d / length, t1 = (d + step) / length;
                segment((Vector2){a.x + (b.x - a.x) * t0, a.y + (b.y - a.y) * t0},
                        (Vector2){a.x + (b.x - a.x) * t1, a.y + (b.y - a.y) * t1}, half, color);
            }
            d += step;
            phase += step;
        }
    }
}

void fill_rect(float x, float y, float w, float h, Color color) {
    DrawRectangleRec((Rectangle){x, y, w, h}, color);
}

void fill_round_rect(float x, float y, float w, float h, float r, Color color) {
    Path path = {0};
    path_round_rect(&path, x, y, w, h, r);
    fill_path(&path, color);
}

void stroke_round_rect(float x, float y, float w, float h, float r, float width, Color color) {
    Path path = {0};
    path_round_rect(&path, x, y, w, h, r);
    stroke_path(&path, true, width, 0, 0, color);
}

void fill_ellipse(float x, float y, float rx, float ry, Color color) {
    Path path = {0};
    path_ellipse(&path, x, y, rx, ry);
    for (int i = 0; i < path.n; i++) {
        triangle((Vector2){x, y}, path.p[i], path.p[(i + 1) % path.n], color);
    }
}

void fill_circle(float x, float y, float r, Color color) {
    fill_ellipse(x, y, r, r, color);
}

void stroke_circle(float x, float y, float r, float width, float on, float off, Color color) {
    Path path = {0};
    path_ellipse(&path, x, y, r, r);
    stroke_path(&path, true, width, on, off, color);
}

void stroke_line(float x1, float y1, float x2, float y2, float width, float on, float off,
                 Color color) {
    Path path = {0};
    path_add(&path, x1, y1);
    path_add(&path, x2, y2);
    stroke_path(&path, false, width, on, off, color);
}

/* Texte. Une police est chargée par couple (face, taille en pixels). */
enum { FACE_REGULAR, FACE_BOLD, FACE_DEJAVU, FACES };
#define CACHE 32

static struct {
    int face, px;
    Font font;
} cache[CACHE];
static int cached;
static float zoom = 1;
static char paths[2][4200];   /* vide : Overpass absent, DejaVu à sa place */

/* Taille raylib (hauteur ascendante + descendante) pour une taille CSS de 1. */
static const float line_ratio[FACES] = {1.266f, 1.266f, 1.164f};

void text_open(void) {
    static const char *const places[] = {"visu/assets", "visu/assets/overpass/static"};
    for (int face = 0; face < 2; face++) {
        paths[face][0] = '\0';
        for (int i = 0; i < 2 && paths[face][0] == '\0'; i++) {
            char path[sizeof paths[0]];
            snprintf(path, sizeof path, "%s../../../%s/Overpass-%s.ttf", GetApplicationDirectory(),
                     places[i], face == FACE_BOLD ? "Bold" : "Regular");
            if (FileExists(path)) {
                snprintf(paths[face], sizeof paths[face], "%s", path);
            }
        }
        if (paths[face][0] == '\0') {
            TraceLog(LOG_WARNING, "police Overpass absente de visu/assets : DejaVu à sa place");
        }
    }
}

void text_close(void) {
    for (int i = 0; i < cached; i++) {
        UnloadFont(cache[i].font);
    }
    cached = 0;
}

void text_set_zoom(float value) {
    if (fabsf(value - zoom) > 0.001f) {
        zoom = value;
        text_close();
    }
}

static const Font *font_get(int face, int px) {
    for (int i = 0; i < cached; i++) {
        if (cache[i].face == face && cache[i].px == px) {
            return &cache[i].font;
        }
    }
    if (cached == CACHE) {
        text_close();
    }
    /* ASCII, Latin-1, puis les signes de la maquette. */
    static const int extra[] = {0x2019, 0x2190, 0x2192, 0x2212, 0x2264, 0x2265, 0x25CB,
                                0x2715, 0x03B1, 0x03B2, 0x03B5, 0x2014, 0x2026};
    static int codepoints[95 + 96 + sizeof extra / sizeof *extra];
    int count = 0;
    for (int c = 32; c < 127; c++) {
        codepoints[count++] = c;
    }
    for (int c = 160; c < 256; c++) {
        codepoints[count++] = c;
    }
    for (size_t i = 0; i < sizeof extra / sizeof *extra; i++) {
        codepoints[count++] = extra[i];
    }
    Font font;
    SetTraceLogLevel(LOG_ERROR);   /* glyphes absents d'Overpass : attendu */
    if (face != FACE_DEJAVU && paths[face][0] != '\0') {
        font = LoadFontEx(paths[face], px, codepoints, count);
    } else {
        font = LoadFontFromMemory(".ttf", _binary_DejaVuSans_ttf_start,
                                  (int)(_binary_DejaVuSans_ttf_end - _binary_DejaVuSans_ttf_start),
                                  px, codepoints, count);
    }
    SetTraceLogLevel(LOG_WARNING);
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
    cache[cached].face = face;
    cache[cached].px = px;
    cache[cached].font = font;
    return &cache[cached++].font;
}

static float text_run(const char *text, float x, float cy, int size, bool bold, Color color,
                      bool draw) {
    float start = x;
    while (*text != '\0') {
        int bytes = 0;
        int c = GetCodepointNext(text, &bytes);
        text += bytes;
        int face = c == 0x2715 || c == 0x03B1 || c == 0x03B2 || c == 0x03B5 ? FACE_DEJAVU
                   : bold ? FACE_BOLD : FACE_REGULAR;
        int px = (int)lroundf(size * line_ratio[face] * zoom);
        const Font *font = font_get(face, px);
        float scale = 1 / zoom;
        float advance = GetGlyphInfo(*font, c).advanceX * scale, shift = 0;
        if (c >= '0' && c <= '9') {
            float widest = 0;
            for (int d = '0'; d <= '9'; d++) {
                widest = fmaxf(widest, GetGlyphInfo(*font, d).advanceX * scale);
            }
            shift = (widest - advance) / 2;
            advance = widest;
        }
        if (draw && c != ' ') {
            DrawTextCodepoint(*font, c, (Vector2){roundf((x + shift) * zoom) * scale,
                                        roundf(cy * zoom - px / 2.0f) * scale}, px * scale, color);
        }
        x += advance;
    }
    return x - start;
}

float text_width(const char *text, int size, bool bold) {
    return text_run(text, 0, 0, size, bold, BLANK, false);
}

float text_draw(const char *text, float x, float cy, int size, bool bold, Color color) {
    return text_run(text, x, cy, size, bold, color, true);
}
