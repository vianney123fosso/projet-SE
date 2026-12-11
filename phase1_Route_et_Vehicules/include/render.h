#ifndef RENDER_H
#define RENDER_H

#include "sim.h"

/* Écrit la route dans buf (L caractères + '\0') : '.' case vide, chiffre = vitesse. */
void render_road(const State *state, char *buf);
void render_line(const State *state);
void render_line_proc(const State *state, int processes);
void render_gaps(const State *state);

#endif /* RENDER_H */
