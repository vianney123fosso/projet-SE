#ifndef SIM_H
#define SIM_H

#include <stdbool.h>
#include <stdint.h>

/* Borne de L, celle de la phase 3 (L_MAX), appliquée dès la tâche 2. */
#define ROAD_LENGTH_MAX 512

/* Configuration de départ (décisions C et E du 11/12). */
enum {
    START_EMPTY,    /* route vide (défaut en route ouverte) */
    START_FULL,     /* une voiture par case, à l'arrêt (V13) */
    START_RANDOM,   /* N cases tirées au hasard, à l'arrêt (défaut en anneau, D29) */
    START_JAM       /* bouchon compact : N voitures à l'arrêt sur les cases 0 à N − 1 */
};

/* Résultat d'un déplacement (vehicle_move). */
enum { MOVE_ON_ROAD, MOVE_EXITED, MOVE_WRAPPED };

/* Id réservé aux tirages du placement initial : jamais attribué à un véhicule, distinct de
   l'id 0 des arrivées (D27). */
#define PLACEMENT_DRAW_ID UINT64_MAX

/* Paramètres du modèle (tâche 2, §4). Valeurs par défaut provisoires : params_default. */
typedef struct {
    int road_length;     /* L */
    int v_max;
    double p;            /* probabilité de ralentissement aléatoire (sous-tâche 2.4) */
    double alpha;        /* probabilité d'arrivée par pas, D20 (sous-tâche 2.5) */
    int v_inj;           /* vitesse maximale à l'entrée, D21 (sous-tâche 2.5) */
    int queue_max;       /* Q_max, D20 (sous-tâche 2.5) */
    long steps;          /* T */
    uint64_t seed;       /* graine des tirages, D27 */
    bool ring;           /* mode anneau (D29) : position modulo L, pas d'arrivée */
    int start;           /* configuration de départ (START_…) */
    int initial_count;   /* N : véhicules au départ pour START_RANDOM et START_JAM */
    long warmup;         /* T0 : pas de mise en régime, non écrits dans les fichiers (D29) */
} Params;

/* D14 : l'état dynamique d'un véhicule est (x, v). id sert à la trace, active à la réserve (D19). */
typedef struct {
    long id;
    int x;
    int v;
    bool active;
} Vehicle;

#define CELL_FREE (-1)

typedef struct {
    const Params *params;
    long t;
    Vehicle *vehicles;   /* réserve de N_MAX = L emplacements, D19 */
    int *occ;            /* occ[c] = indice dans vehicles, ou CELL_FREE, D18 */
    int *vnew;           /* nouvelles vitesses, une case par emplacement (D13) */
    long *order_before;  /* id dans l'ordre des positions, à t (contrôle V2) */
    long *order_after;   /* id dans l'ordre des positions, à t + 1 (contrôle V2) */
    int order_count;     /* nombre d'id dans order_before (contrôle V2) */
    int queue;           /* véhicules en attente d'entrée, D20 */
    long next_id;
    long arrivals, entries, exits, lost;
    long passages;       /* véhicules qui franchissent la limite x = L (sortie ou retour en 0) */
    long placed;         /* véhicules posés à la main, pour V4 uniquement (R20, option 1) */
} State;

void params_default(Params *params);
void params_check(const Params *params);

void state_init(State *state, const Params *params);
void state_attach(State *state, const Params *params, Vehicle *vehicles, int *occ, int *vnew,
                  long *order_before, long *order_after);
void state_free(State *state);
int state_place(State *state, int x, int v);
void grid_rebuild(State *state);
int state_active_count(const State *state);

int gap(const int *occ, int road_length, int x, int v_max, bool ring);
int initial_positions(const Params *params, int *cells);
void state_start(State *state);
int new_velocity(const Vehicle *car, const int *occ, const Params *params, double u);
void step_begin(State *state);
void vehicle_compute(State *state, int i);
int vehicle_move(State *state, int i);
int step_end(State *state);
void entry_cancel(State *state, int slot);
void sim_step(State *state);

#endif /* SIM_H */
