/* Rôle : état du modèle de trafic, paramètres et pas de simulation séquentiel.
 * Décisions : D13 à D21, D27, D29, D40.
 * Invariants : au plus un véhicule par cellule (V1), conservation (V4).
 * Fonctions clés : sim_step, new_velocity, vehicle_compute, vehicle_move, step_end.
 */
#ifndef MODELE_SIM_H
#define MODELE_SIM_H

#include "../config.h"
#include "../se/conflit.h"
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
/* Arrivées de la voie 1 (la voie 0 garde l'id 0) et classe d'un entrant : canaux distincts du
   freinage, dont les id sont ceux des véhicules (D27, R64). */
#define ARRIVAL1_DRAW_ID (UINT64_MAX - 1)
#define CLASS_DRAW_ID (UINT64_MAX - 2)
/* Giratoire : arrivées et destinations, un canal par branche (ids CHANNEL - branche). */
#define GIR_ARRIVAL_DRAW_ID (UINT64_MAX - 16)
#define GIR_DEST_DRAW_ID (UINT64_MAX - 32)
#define PED_ARRIVAL_DRAW_ID (UINT64_MAX - 48)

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
    int lanes;           /* 1 ou 2 voies de même sens ; alpha et queue_max valent par voie */
    double gamma;        /* probabilité qu'un entrant soit une ambulance (R64) */
    long inject_t;       /* instant d'injection d'une ambulance, -1 : aucune (R64) */
    int inject_lane;     /* voie de l'ambulance injectée */
    int pending_amb;     /* demandes CMD_INJECT_AMB en attente d'une entrée libre */
    bool priority;       /* priorité ambulance : cession devant l'ambulance active (R50) */
    /* Giratoire (tâche 8). Interrupteurs à 0 : témoin sans protection (R67, R68). */
    bool giratoire;
    bool ring_priority;  /* R24 : on n'entre que si la fenêtre sur la voie extérieure est libre */
    bool exit_lap;       /* R25 : sortie occupée, faux : attendre ; vrai : tour de plus */
    bool fold_lap;       /* R68 : rabattement manqué, faux : attendre ; vrai : tour de plus */
    /* Piétons et politiques (tâche 10, giratoire). Tout à 0 : témoin sans piétons. */
    double beta;         /* probabilité d'arrivée piétonne par flux et par pas (R61) */
    int tau_p;           /* pas par moitié de passage */
    int q_p;             /* file piétonne maximale par flux */
    bool guarantee;      /* R70 : G1 (passage) et G2 (K <= N - 1 par voie) */
    bool tolerant;       /* R71 : G2, G1 relâché, reprise d'une vague bloquée */
    bool antifamine;     /* R72 : M_p, M_e, ell_max */
    bool rule_c3;        /* R46, R66 */
    double tol_eps;
    int tol_horizon;
} Params;

/* D14 : état dynamique d'un véhicule (cellule x, vitesse v), augmenté de la voie (portée par la
   cellule : x = voie * L + position) et de la cession en cours (R57). */
typedef struct {
    long id;
    int x;
    int v;
    int wait_steps;      /* pas consécutifs à v = 0 (tâche 11) */
    bool active;
    VehicleClass cls;    /* paramètre */
    bool injected;       /* ambulance injectée (rendue à l'attente si fork échoue) */
    bool displaced;      /* rangé : a quitté sa voie pour céder et n'y est pas revenu */
    bool yielding;       /* cède le passage à une ambulance dans ce pas (giratoire) */
    long enter_t;        /* instant d'entrée dans le réseau (temps de parcours) */
    long yield_to;       /* id de l'ambulance qui l'a fait se ranger */
    /* Projet du pas, écrit par le véhicule en phase 1, corrigé par le parent (arbitrage). */
    bool change;         /* demande la voie voisine */
    bool heir;           /* héritier de priorité */
    int v_stay;          /* vitesse s'il reste sur sa voie */
    long amb_seen;       /* ambulance vue derrière à t, 0 : aucune */
    int dest;            /* giratoire : branche de sortie, -1 ailleurs (R21) */
    int missed;          /* giratoire : rabattements manqués (ell_max, R72) */
} Vehicle;

#define CELL_FREE (-1)

/* File d'entrée du giratoire : destinations des véhicules en attente, premier arrivé premier. */
typedef struct {
    int head, count;
    uint8_t dest[GIR_QUEUE_MAX];
} GirQueue;

/* Flux piéton : half 0 au trottoir, 1 ou 2 sur la première ou la seconde moitié. */
typedef struct {
    int queue, wave, half, timer, stuck, served, pause;
} PedFlow;

typedef struct {
    int arrive, go;      /* proposition du processus de flux, lue par le parent */
} PedIntent;

/* Contrôles posés par le parent sur une cellule du giratoire. */
enum { GATE_PED = 1, GATE_TOKEN = 2, GATE_LMAX = 4 };

typedef struct {
    Params *params;
    Graph graph;         /* graphe des cellules (D40) */
    long t;
    Vehicle *vehicles;   /* réserve de MAX_VEHICLES emplacements (D19) */
    int *occ;            /* occ[c] = indice dans vehicles, ou CELL_FREE (D18) */
    int *vnew;           /* nouvelles vitesses, une case par emplacement (D13) */
    long *order_before;  /* id dans l'ordre des positions à t (contrôle V2) */
    long *order_after;   /* id dans l'ordre des positions à t + 1 (contrôle V2) */
    int order_count;     /* nombre d'id dans order_before (contrôle V2) */
    int queue;           /* véhicules en attente d'entrée, voie 0 (D20) */
    int queue1;          /* voie 1 */
    int pending[MAX_LANES];  /* ambulances injectées en attente d'entrée */
    GirQueue gq[GIR_FILES];  /* giratoire : file 2 * branche + voie */
    int entered[GIR_FILES];  /* emplacements entrés au dernier pas */
    int entered_count;
    PedFlow ped[PED_FLOWS];
    PedIntent ped_intent[PED_FLOWS];
    long ped_arrivals, ped_crossed, ped_lost;
    uint8_t gate[GIR_CELLS];
    int entry_wait[GIR_FILES];
    long next_id;
    long arrivals, entries, exits, lost;
    long passages;       /* véhicules franchissant la limite de sortie ou de tour */
    long placed;         /* véhicules posés à la main, pour V4 uniquement */
    long amb_arrivals;   /* ambulances entrées (arrivées ou injection) */
    long amb_exits;      /* ambulances sorties */
    long amb_time_sum;   /* somme des temps de parcours des ambulances sorties */
} State;

/* Cellules de la route, donc emplacements de la réserve (D19). */
static inline int params_cells(const Params *params) {
    return params->giratoire ? GIR_CELLS : params->lanes * params->road_length;
}

/* Véhicules en attente, toutes voies. */
static inline int state_queue_total(const State *state) {
    int total = state->queue + state->queue1;
    for (int f = 0; f < GIR_FILES; f++) {
        total += state->gq[f].count;
    }
    return total;
}

void params_default(Params *params);
void params_check(const Params *params);

void state_init(State *state, Params *params);
void state_attach(State *state, Params *params, Vehicle *vehicles, int *occ, int *vnew,
                  long *order_before, long *order_after);
void state_free(State *state);
int state_place(State *state, int x, int v);
/* Active un emplacement libre de la réserve en x (libre), avec un nouvel id. */
int state_activate(State *state, int x, int v);
int state_place_class(State *state, int x, int v, VehicleClass cls);
/* Arbitrage entre les deux phases : parent seul (R65). Sans effet à une voie. */
void step_arbitrate(State *state);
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
