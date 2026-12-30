/* Rôle : affichage texte ASCII de la route et des compteurs sur stdout.
 * Décisions : D18 (route 1 voie).
 * Invariants : aucun effet sur l'état de la simulation.
 * Fonctions clés : render_road, render_line, render_line_proc, render_gaps.
 */
#ifndef IO_RENDER_H
#define IO_RENDER_H

#include "../modele/sim.h"

/* Écrit la route dans buf (L caractères + '\0') : '.' case vide, chiffre = vitesse. */
void render_road(const State *state, char *buf);
void render_line(const State *state);
void render_line_proc(const State *state, int processes);
void render_gaps(const State *state);

#endif /* IO_RENDER_H */
