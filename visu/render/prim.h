/* Rôle : primitives de dessin à la manière du SVG (polygones, traits, pointillés) et texte.
 * Décisions : D33, D41.
 * Invariants : raylib confinée à l'affichage ; coordonnées dans le repère courant de rlgl.
 */
#ifndef PRIM_H
#define PRIM_H

#include "raylib.h"
#include <stdbool.h>

#define RGB(hex) ((Color){((hex) >> 16) & 0xFF, ((hex) >> 8) & 0xFF, (hex) & 0xFF, 255})

#define PATH_MAX_POINTS 256

typedef struct {
    Vector2 p[PATH_MAX_POINTS];
    int n;
} Path;

void path_add(Path *path, float x, float y);
void path_cubic(Path *path, Vector2 c1, Vector2 c2, Vector2 end);   /* depuis le dernier point */
void path_ellipse(Path *path, float cx, float cy, float rx, float ry);
void path_round_rect(Path *path, float x, float y, float w, float h, float r);

void fill_path(const Path *path, Color color);                      /* polygone simple */
/* Trait à bouts droits ; on = 0 : trait plein. Raccords à onglet limité à 4, comme en SVG. */
void stroke_path(const Path *path, bool closed, float width, float on, float off, Color color);

void fill_rect(float x, float y, float w, float h, Color color);
void fill_round_rect(float x, float y, float w, float h, float r, Color color);
void stroke_round_rect(float x, float y, float w, float h, float r, float width, Color color);
void fill_circle(float x, float y, float r, Color color);
void fill_ellipse(float x, float y, float rx, float ry, Color color);
void stroke_circle(float x, float y, float r, float width, float on, float off, Color color);
void stroke_line(float x1, float y1, float x2, float y2, float width, float on, float off,
                 Color color);

void text_open(void);
void text_close(void);
void text_set_zoom(float zoom);   /* pixels par unité : les glyphes sont chargés à cette taille */
/* size : taille CSS en px ; cy : milieu de la ligne. Chiffres à chasse fixe. */
float text_width(const char *text, int size, bool bold);
float text_draw(const char *text, float x, float cy, int size, bool bold, Color color);

#endif /* PRIM_H */
