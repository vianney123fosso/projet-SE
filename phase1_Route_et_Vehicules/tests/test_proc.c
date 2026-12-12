#include "check.h"
#include "proc.h"
#include "render.h"
#include "sim.h"
#include <string.h>

/* Phase 3 : la version multiprocessus et la version séquentielle avancent pas à pas sur les
   mêmes paramètres ; route, compteurs et t doivent être identiques à chaque pas (D28, V11
   en mémoire), avec un processus vivant par véhicule (V12). */

typedef struct {
    int x, v;
} Placement;

static void compare(const char *name, Params params, const Placement *placed, int n_placed,
                    const char *const *expected, int n_expected) {
    State seq;
    state_init(&seq, &params);
    Shared *shared = proc_create(&params);
    CHECK(shared != NULL, "%s : proc_create", name);
    if (shared == NULL) {
        state_free(&seq);
        return;
    }
    if (n_placed < 0) {
        /* Configuration de départ de params.start, comme ./sim et ./sim_proc. */
        state_start(&seq);
        CHECK(proc_start(shared) == 0, "%s : proc_start", name);
    }
    for (int k = 0; k < n_placed; k++) {
        state_place(&seq, placed[k].x, placed[k].v);
        CHECK(proc_place(shared, placed[k].x, placed[k].v) >= 0, "%s : proc_place", name);
    }
    grid_rebuild(&seq);

    char road_seq[ROAD_LENGTH_MAX + 1], road_proc[ROAD_LENGTH_MAX + 1];
    int mismatches = 0;
    for (long t = 0; t <= params.steps; t++) {
        const State *p = &shared->state;
        render_road(&seq, road_seq);
        render_road(p, road_proc);
        bool same = strcmp(road_seq, road_proc) == 0 && seq.t == p->t &&
                    seq.arrivals == p->arrivals && seq.entries == p->entries &&
                    seq.exits == p->exits && seq.lost == p->lost && seq.queue == p->queue &&
                    seq.passages == p->passages;
        if (!same && mismatches++ < 3) {
            CHECK(false, "%s, t=%ld : %s / %s", name, t, road_seq, road_proc);
        }
        CHECK(shared->alive == state_active_count(p), "%s, t=%ld : %d processus pour %d véhicules",
              name, t, shared->alive, state_active_count(p));
        if (t < n_expected) {
            CHECK(strcmp(road_proc, expected[t]) == 0, "%s, t=%ld : %s, attendu %s", name, t,
                  road_proc, expected[t]);
        }
        if (t < params.steps) {
            sim_step(&seq);
            CHECK(proc_step(shared) == 0, "%s : proc_step à t=%ld", name, t);
        }
    }
    CHECK(mismatches == 0, "%s : %d pas différents", name, mismatches);
    printf("  %s : %ld pas, %ld entrées, %ld sorties, %ld échecs de fork\n", name, params.steps,
           shared->state.entries, shared->state.exits, shared->fork_failures);

    CHECK(proc_destroy(shared) == 0, "%s : fin (V12, plus aucun fils)", name);
    state_free(&seq);
}

int main(void) {
    Params params;

    /* V5 avec un processus par véhicule. */
    params_default(&params);
    params.road_length = 10;
    params.v_max = 3;
    params.alpha = 0.0;
    params.steps = 3;
    const Placement v5[] = {{5, 2}, {3, 2}, {0, 0}};
    const char *const v5_expected[] = {"0..2.2....", ".1..1...3.", "...2..2..."};
    compare("V5", params, v5, 3, v5_expected, 3);

    /* V6 (tâche 3.1) : un seul véhicule créé par fork à t = 0. */
    params_default(&params);
    params.road_length = 50;
    params.alpha = 0.0;
    params.steps = 13;
    const Placement v6[] = {{0, 0}};
    compare("V6", params, v6, 1, NULL, 0);

    /* Flux (V11) : L = 30, α = 0.5, p = 0.3, T = 500, graines 1 à 5. */
    for (uint64_t seed = 1; seed <= 5; seed++) {
        params_default(&params);
        params.alpha = 0.5;
        params.p = 0.3;
        params.steps = 500;
        params.seed = seed;
        char name[32];
        snprintf(name, sizeof name, "flux graine %llu", (unsigned long long)seed);
        compare(name, params, NULL, 0, NULL, 0);
    }

    /* V11, second cas : α = 1, v_inj = v_max. */
    params_default(&params);
    params.alpha = 1.0;
    params.v_inj = params.v_max;
    params.p = 0.3;
    params.steps = 500;
    compare("alpha 1, v_inj = v_max", params, NULL, 0, NULL, 0);

    /* Charge (complète V13, limitée par l'entrée, R36) : route pleine au départ, L = 500,
       donc 500 processus véhicules simultanés, puis résorption du bouchon. */
    params_default(&params);
    params.road_length = 500;
    params.alpha = 1.0;
    params.p = 0.2;
    params.steps = 3000;
    static Placement full[ROAD_LENGTH_MAX];
    for (int x = 0; x < params.road_length; x++) {
        full[x].x = x;
        full[x].v = 0;
    }
    compare("charge, route pleine (500 processus)", params, full, params.road_length, NULL, 0);

    /* V13, route pleine par la configuration de départ (décision C) : L = 500, p = 0.2. */
    params_default(&params);
    params.road_length = 500;
    params.alpha = 1.0;
    params.p = 0.2;
    params.steps = 3000;
    params.start = START_FULL;
    compare("V13, -c pleine (500 processus)", params, NULL, -1, NULL, 0);

    /* Anneau (D29) : les passages se comptent dans le parent (position qui décroît). */
    for (uint64_t seed = 1; seed <= 3; seed++) {
        params_default(&params);
        params.road_length = 40;
        params.ring = true;
        params.alpha = 0.0;
        params.p = 0.3;
        params.start = START_RANDOM;
        params.initial_count = 15;
        params.steps = 1000;
        params.seed = seed;
        char name[48];
        snprintf(name, sizeof name, "anneau N = 15, graine %llu", (unsigned long long)seed);
        compare(name, params, NULL, -1, NULL, 0);
    }
    params_default(&params);
    params.road_length = 6;
    params.ring = true;
    params.alpha = 0.0;
    params.steps = 4;
    const Placement ring2[] = {{3, 0}, {0, 0}};
    const char *const ring2_expected[] = {"0..0..", ".1..1.", "2..2..", "..2..2", ".2..2."};
    compare("anneau, deux véhicules", params, ring2, 2, ring2_expected, 5);

    return check_report("test_proc (phase 3)");
}
