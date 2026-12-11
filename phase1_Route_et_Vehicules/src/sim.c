#include "sim.h"
#include "alea.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

void params_default(Params *params) {
    assert(params != NULL);

    /* Valeurs provisoires (tâche 2, §4) : essais seulement, pas des valeurs du modèle. */
    params->road_length = 30;
    params->v_max = 5;
    params->p = 0.0;
    params->alpha = 0.3;
    params->v_inj = 0;
    params->queue_max = 10;
    params->steps = 50;
    params->seed = 1;
}

void params_check(const Params *params) {
    assert(params != NULL);

    /* Contrôles du §4 de la tâche 2. v_max ≤ 9 : un chiffre par case à l'affichage. */
    assert(params->road_length >= 1 && params->road_length <= ROAD_LENGTH_MAX);
    assert(params->v_max >= 1 && params->v_max <= 9);
    assert(params->p >= 0.0 && params->p <= 1.0);
    assert(params->alpha >= 0.0 && params->alpha <= 1.0);
    assert(params->v_inj >= 0 && params->v_inj <= params->v_max);
    assert(params->queue_max >= 0);
    assert(params->steps >= 0);
}

static void *alloc_or_die(size_t count, size_t size) {
    void *ptr = calloc(count, size);
    if (ptr == NULL) {
        fprintf(stderr, "erreur : allocation de %zu éléments impossible\n", count);
        exit(EXIT_FAILURE);
    }
    return ptr;
}

void state_init(State *state, const Params *params) {
    assert(state != NULL);
    params_check(params);
    size_t n = (size_t)params->road_length;

    /* D19 : N_MAX = L, une seule allocation, au départ. */
    state_attach(state, params, alloc_or_die(n, sizeof(Vehicle)), alloc_or_die(n, sizeof(int)),
                 alloc_or_die(n, sizeof(int)), alloc_or_die(n, sizeof(long)),
                 alloc_or_die(n, sizeof(long)));
}

/* Initialise l'état sur des tableaux fournis, de taille ≥ L (phase 3 : mémoire partagée, D24). */
void state_attach(State *state, const Params *params, Vehicle *vehicles, int *occ, int *vnew,
                  long *order_before, long *order_after) {
    assert(state != NULL);
    params_check(params);
    int n = params->road_length;

    state->params = params;
    state->t = 0;
    state->vehicles = vehicles;
    state->occ = occ;
    state->vnew = vnew;
    state->order_before = order_before;
    state->order_after = order_after;
    state->order_count = 0;
    state->queue = 0;
    state->next_id = 1;
    state->arrivals = 0;
    state->entries = 0;
    state->exits = 0;
    state->lost = 0;
    state->placed = 0;

    for (int i = 0; i < n; i++) {
        state->vehicles[i].active = false;
        state->occ[i] = CELL_FREE;
    }
}

void state_free(State *state) {
    assert(state != NULL);

    free(state->vehicles);
    free(state->occ);
    free(state->vnew);
    free(state->order_before);
    free(state->order_after);
    state->vehicles = NULL;
    state->occ = NULL;
    state->vnew = NULL;
    state->order_before = NULL;
    state->order_after = NULL;
}

/* Active un emplacement libre de la réserve en case x (libre), avec un nouvel id (D19, D27). */
static int activate(State *state, int x, int v) {
    for (int i = 0; i < state->params->road_length; i++) {
        if (!state->vehicles[i].active) {
            state->vehicles[i].id = state->next_id++;
            state->vehicles[i].x = x;
            state->vehicles[i].v = v;
            state->vehicles[i].active = true;
            state->occ[x] = i;
            return i;
        }
    }

    /* D19 : cas impossible, la case x étant libre, au plus L − 1 véhicules sont actifs. Le
       « refus » prévu par D19 est un assert : pas de retour silencieux (R23). */
    assert(false);
    return -1;
}

/* Placement manuel d'une configuration initiale (tests). Renvoie l'indice dans la réserve. */
int state_place(State *state, int x, int v) {
    assert(state != NULL);
    const Params *params = state->params;
    assert(x >= 0 && x < params->road_length);
    assert(v >= 0 && v <= params->v_max);
    /* D15 : la configuration initiale doit respecter l'exclusion. */
    assert(state->occ[x] == CELL_FREE);

    int i = activate(state, x, v);
    state->placed++;
    return i;
}

void grid_rebuild(State *state) {
    assert(state != NULL);
    int n = state->params->road_length;

    for (int c = 0; c < n; c++) {
        state->occ[c] = CELL_FREE;
    }

    for (int i = 0; i < n; i++) {
        const Vehicle *car = &state->vehicles[i];
        if (!car->active) {
            continue;
        }
        assert(car->x >= 0 && car->x < n);
        /* V1 : au plus un véhicule par case (D15). */
        assert(state->occ[car->x] == CELL_FREE);
        state->occ[car->x] = i;
    }
}

int state_active_count(const State *state) {
    assert(state != NULL);

    int count = 0;
    for (int i = 0; i < state->params->road_length; i++) {
        if (state->vehicles[i].active) {
            count++;
        }
    }
    return count;
}

/* D18 : cases libres devant x, plafonné à v_max ; les cases d'indice ≥ L sont libres (H-02). */
int gap(const int *occ, int road_length, int x, int v_max) {
    assert(occ != NULL);
    assert(x >= 0 && x < road_length);
    assert(v_max >= 1);

    int g = 0;
    while (g < v_max && (x + g + 1 >= road_length || occ[x + g + 1] == CELL_FREE)) {
        g++;
    }

    assert(g >= 0 && g <= v_max);
    return g;
}

/* Nouvelle vitesse d'un véhicule (D4) : ne lit que son état, la grille à t, les paramètres et
   son tirage u = tirage(graine, id, t) (D27).
   Fonction isolée : elle deviendra le travail d'un processus véhicule. */
int new_velocity(const Vehicle *car, const int *occ, const Params *params, double u) {
    assert(car != NULL && occ != NULL && params != NULL);
    assert(u >= 0.0 && u < 1.0);
    assert(car->active);
    assert(car->v >= 0 && car->v <= params->v_max);

    /* Étape 1, D6 : accélération de 1, plafonnée à v_max. */
    int v = car->v + 1;
    if (v > params->v_max) {
        v = params->v_max;
    }

    /* Étape 2, D7 et D18 : la vitesse ne dépasse pas l'écart lu sur la grille à t. */
    int g = gap(occ, params->road_length, car->x, params->v_max);
    if (v > g) {
        v = g;
    }

    /* Étape 3 : avec la probabilité p, ralentir de 1 sans descendre sous 0. */
    if (u < params->p && v > 0) {
        v -= 1;
    }

    /* V3 : bornes et sécurité. */
    assert(v >= 0 && v <= params->v_max);
    assert(v <= g);
    return v;
}

#ifdef VERIFS
/* Ids des véhicules actifs dans l'ordre des positions croissantes. Renvoie leur nombre. */
static int list_order(const State *state, long *ids) {
    int count = 0;
    for (int c = 0; c < state->params->road_length; c++) {
        int i = state->occ[c];
        if (i != CELL_FREE) {
            ids[count++] = state->vehicles[i].id;
        }
    }
    return count;
}
#endif

/* Un pas (SPEC.md §5.3) est découpé en morceaux réutilisés par la version séquentielle
   (sim_step) et par la version multiprocessus (phase 3, D25) :
   step_begin ; vehicle_compute pour chaque véhicule ; vehicle_move pour chaque véhicule ;
   comptage des sorties ; step_end. */

void step_begin(State *state) {
    assert(state != NULL);
#ifdef VERIFS
    state->order_count = list_order(state, state->order_before);
#endif
}

/* Étape 1 pour un véhicule : nouvelle vitesse sur l'état à t (D13), tirage D27. N'écrit que
   vnew[i] (D26). */
void vehicle_compute(State *state, int i) {
    assert(state != NULL);
    const Vehicle *car = &state->vehicles[i];
    assert(car->active);

    double u = tirage(state->params->seed, (uint64_t)car->id, (uint64_t)state->t);
    state->vnew[i] = new_velocity(car, state->occ, state->params, u);
}

/* Étapes 2 et 3 pour un véhicule : déplacement, puis sortie s'il dépasse la dernière case
   (D9, D19). N'écrit que l'emplacement i (D26). Renvoie true si le véhicule est sorti. */
bool vehicle_move(State *state, int i) {
    assert(state != NULL);
    Vehicle *car = &state->vehicles[i];
    assert(car->active);

    car->x += state->vnew[i];
    car->v = state->vnew[i];
    if (car->x >= state->params->road_length) {
        car->active = false;
        return true;
    }
    return false;
}

/* Étapes 4 à 6 et contrôles, puis t ← t + 1. Les sorties du pas doivent déjà être comptées
   dans state->exits. Renvoie l'emplacement du véhicule entré, ou −1. */
int step_end(State *state) {
    assert(state != NULL);
    const Params *params = state->params;
    int n = params->road_length;

    /* Étape 4 : grille à t + 1 ; grid_rebuild vérifie V1 (exclusion). */
    grid_rebuild(state);

#ifdef VERIFS
    /* V2 : l'ordre relatif des véhicules restés sur la route est inchangé. Les sortis sont
       les plus avancés, donc la liste après le pas est un préfixe de la liste avant. */
    int count_after = list_order(state, state->order_after);
    assert(count_after <= state->order_count);
    for (int k = 0; k < count_after; k++) {
        assert(state->order_after[k] == state->order_before[k]);
    }
#endif

    /* Étape 5, D20 : au plus une arrivée par pas, tirage d'id 0 (D27) ; file bornée. */
    if (tirage(params->seed, 0, (uint64_t)state->t) < params->alpha) {
        state->arrivals++;
        if (state->queue < params->queue_max) {
            state->queue++;
        } else {
            state->lost++;
        }
    }

    /* Étape 6, D21 : entrée en case 0 si elle est libre après les déplacements, vitesse
       bornée par l'écart lu sur la grille à t + 1. */
    int entered = -1;
    if (state->occ[0] == CELL_FREE && state->queue > 0) {
        int g = gap(state->occ, n, 0, params->v_max);
        int v = params->v_inj < g ? params->v_inj : g;
        entered = activate(state, 0, v);
        state->queue--;
        state->entries++;
    }

#ifdef VERIFS
    /* V4 : conservation. Les véhicules posés à la main comptent à part (R20, option 1). */
    assert(state->arrivals == state->entries + state->queue + state->lost);
    assert(state->entries + state->placed == state->exits + state_active_count(state));
#endif
    assert(state->queue >= 0 && state->queue <= params->queue_max);

    state->t++;
    return entered;
}

/* Annule l'entrée faite par step_end (phase 3 : échec de fork). Le véhicule retourne dans la
   file et son id sera réattribué à la prochaine entrée. */
void entry_cancel(State *state, int slot) {
    assert(state != NULL);
    Vehicle *car = &state->vehicles[slot];
    assert(car->active && car->x == 0 && state->occ[0] == slot);
    assert(car->id == state->next_id - 1);

    car->active = false;
    state->occ[0] = CELL_FREE;
    state->next_id--;
    state->queue++;
    state->entries--;
    assert(state->queue <= state->params->queue_max);
}

/* Un pas de t à t + 1, version séquentielle (SPEC.md §5.3). */
void sim_step(State *state) {
    assert(state != NULL);
    int n = state->params->road_length;

    step_begin(state);

    /* Étape 1 : toutes les nouvelles vitesses sur l'état à t, avant tout déplacement (D13). */
    for (int i = 0; i < n; i++) {
        if (state->vehicles[i].active) {
            vehicle_compute(state, i);
        }
    }

    /* Étapes 2 et 3 : déplacements et sorties. */
    for (int i = 0; i < n; i++) {
        if (state->vehicles[i].active && vehicle_move(state, i)) {
            state->exits++;
        }
    }

    step_end(state);
}
