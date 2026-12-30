/* Rôle : état du modèle de trafic, paramètres et pas de simulation séquentiel.
 * Décisions : D13 à D21, D27, D29, D40.
 * Invariants : au plus un véhicule par cellule (V1), conservation (V4).
 * Fonctions clés : sim_step, new_velocity, vehicle_compute, vehicle_move, step_end.
 */
#ifndef MODELE_SIM_H
#define MODELE_SIM_H

#include "../config.h"
#include "graphe.h"
#include <stdbool.h>
#include <stdint.h>

/* Borne historique de L (conservée pour compatibilité des tests). */
#define ROAD_LENGTH_MAX MAX_CELLS

/* Configuration de départ (décisions C et E du 11/12). */
enum {
    START_EMPTY,    /* route vide (défaut en route ouverte) */
    START_FULL,     /* une voiture par case, à l'arrêt (V13) */
    START_RANDOM,   /* N cases tirées au hasard, à l'arrêt (défaut en anneau, D29) */
    START_JAM       /* bouchon compact : N voitures à l'arrêt sur les cases 0 à N - 1 */
};

/* Résultat d'un déplacement (vehicle_move). */
enum { MOVE_ON_ROAD, MOVE_EXITED, MOVE_WRAPPED };

/* Id réservé aux tirages du placement initial (D27). */
#define PLACEMENT_DRAW_ID UINT64_MAX

typedef struct {
    int road_length;     /* L */
    int v_max;
    double p;            /* probabilité de ralentissement aléatoire */
    double alpha;        /* probabilité d'arrivée par pas (D20) */
    int v_inj;           /* vitesse maximale à l'entrée (D21) */
    int queue_max;       /* Q_max (D20) */
    long steps;          /* T */
    uint64_t seed;       /* graine des tirages (D27) */
    bool ring;           /* mode anneau (D29) */
    int start;           /* configuration de départ (START_...) */
    int initial_count;   /* N : véhicules au départ pour START_RANDOM et START_JAM */
    long warmup;         /* T0 : pas de mise en régime, non écrits dans les CSV (D29) */
} Params;

/* D14 : état dynamique d'un véhicule (cellule x, vitesse v). */
typedef struct {
    long id;
    int x;
    int v;
    bool active;
} Vehicle;

#define CELL_FREE (-1)

typedef struct {
    const Params *params;
    Graph graph;         /* graphe des cellules (D40) */
    long t;
    Vehicle *vehicles;   /* réserve de MAX_VEHICLES emplacements (D19) */
    int *occ;            /* occ[c] = indice dans vehicles, ou CELL_FREE (D18) */
    int *vnew;           /* nouvelles vitesses, une case par emplacement (D13) */
    long *order_before;  /* id dans l'ordre des positions à t (contrôle V2) */
    long *order_after;   /* id dans l'ordre des positions à t + 1 (contrôle V2) */
    int order_count;     /* nombre d'id dans order_before (contrôle V2) */
    int queue;           /* véhicules en attente d'entrée (D20) */
    long next_id;
    long arrivals, entries, exits, lost;
    long passages;       /* véhicules franchissant la limite de sortie ou de tour */
    long placed;         /* véhicules posés à la main, pour V4 uniquement */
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

int gap(const Graph *graph, const int *occ, int x, int v_max);
int initial_positions(const Params *params, int *cells);
void state_start(State *state);
int new_velocity(const Vehicle *car, const Graph *graph, const int *occ,
                 const Params *params, double u);
void step_begin(State *state);
void vehicle_compute(State *state, int i);
int vehicle_move(State *state, int i);
int step_end(State *state);
void entry_cancel(State *state, int slot);
void sim_step(State *state);

#endif /* MODELE_SIM_H */
