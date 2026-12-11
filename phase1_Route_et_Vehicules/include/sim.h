#ifndef SIM_H
#define SIM_H

#include <stdbool.h>
#include <stdint.h>

/* Borne de L, celle de la phase 3 (L_MAX), appliquée dès la tâche 2. */
#define ROAD_LENGTH_MAX 512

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

int gap(const int *occ, int road_length, int x, int v_max);
int new_velocity(const Vehicle *car, const int *occ, const Params *params, double u);
void step_begin(State *state);
void vehicle_compute(State *state, int i);
bool vehicle_move(State *state, int i);
int step_end(State *state);
void entry_cancel(State *state, int slot);
void sim_step(State *state);

#endif /* SIM_H */
