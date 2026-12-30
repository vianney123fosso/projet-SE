#define _POSIX_C_SOURCE 200809L /* mkdtemp */

#include "check.h"
#include "io/output.h"
#include "modele/sim.h"
#include "se/proc.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* Route à deux voies et ambulance : scénario déterministe (cession, rangement, dépassement,
   retour), arbitrage dans le modèle, invariants V1, V3, V4, colonne lane, sim = sim_proc. */

#define L 40

static const Vehicle *by_id(const State *s, long id) {
    for (int i = 0; i < params_cells(s->params); i++) {
        if (s->vehicles[i].active && s->vehicles[i].id == id) {
            return &s->vehicles[i];
        }
    }
    return NULL;
}

/* V1 (une cellule, un véhicule), V3 (vitesse, voie), V4 (conservation). */
static void invariants(const State *s) {
    const Params *p = s->params;
    static char seen[MAX_CELLS];
    memset(seen, 0, sizeof seen);
    for (int i = 0; i < params_cells(p); i++) {
        const Vehicle *car = &s->vehicles[i];
        if (!car->active) {
            continue;
        }
        CHECK(car->x >= 0 && car->x < params_cells(p), "t=%ld : cellule %d", s->t, car->x);
        CHECK(!seen[car->x], "t=%ld : collision en cellule %d", s->t, car->x);
        seen[car->x] = 1;
        CHECK(car->v >= 0 && car->v <= p->v_max, "t=%ld : v = %d", s->t, car->v);
        CHECK(s->graph.cells[car->x].lane == car->x / p->road_length, "t=%ld : voie", s->t);
    }
    CHECK(s->arrivals == s->entries + s->queue + s->queue1 + s->pending[0] + s->pending[1] +
                             s->lost, "t=%ld : conservation des arrivées", s->t);
    CHECK(s->entries + s->placed == s->exits + state_active_count(s), "t=%ld : conservation", s->t);
}

static Params two_lanes(void) {
    Params params;
    params_default(&params);
    params.lanes = 2;
    params.road_length = L;
    params.alpha = 0.0;
    return params;
}

static void scenario(void) {
    Params params = two_lanes();
    State s;
    state_init(&s, &params);
    state_place_class(&s, 0, 0, VEH_CLASS_AMBULANCE);   /* id 1 */
    state_place(&s, 3, 0);                              /* id 2 */

    /* t = 0 -> 1 : id 2 voit l'ambulance à 3 cases et change de voie, v' = 1. */
    sim_step(&s);
    const Vehicle *car = by_id(&s, 2);
    CHECK(car != NULL && car->x == L + 4 && car->v == 1 && car->displaced && car->yield_to == 1,
          "rangement au premier pas");

    bool passed = false, returned = false;
    while (s.t < 12 && !returned) {
        sim_step(&s);
        invariants(&s);
        car = by_id(&s, 2);
        const Vehicle *amb = by_id(&s, 1);
        CHECK(car != NULL && amb != NULL, "les deux véhicules sont sur la route");
        if (car == NULL || amb == NULL) {
            break;
        }
        CHECK(amb->x < L, "l'ambulance reste sur sa voie");
        if (car->displaced) {
            CHECK(car->v <= params.v_max - 1, "t=%ld : rangé à v = %d", s.t, car->v);
            passed = passed || amb->x > car->x - L;
        } else {
            returned = true;
            CHECK(passed && car->x < L && car->x < amb->x, "retour derrière l'ambulance");
        }
    }
    CHECK(returned, "le véhicule n'est pas revenu sur sa voie");
    state_free(&s);
}

/* g = 0 : décalage latéral sans avancer (R62). */
static void lateral(void) {
    Params params = two_lanes();
    State s;
    state_init(&s, &params);
    state_place_class(&s, 4, 0, VEH_CLASS_AMBULANCE);
    state_place(&s, 5, 0);
    state_place(&s, 6, 0);
    sim_step(&s);
    const Vehicle *car = by_id(&s, 2);
    CHECK(car != NULL && car->x == L + 5 && car->v == 0, "décalage sur place");
    invariants(&s);
    state_free(&s);
}

/* Un véhicule rangé et un véhicule de la voie voisine demandent la même cellule : le
   changement l'emporte (héritier), l'autre s'arrête une case avant. */
static void conflict(void) {
    Params params = two_lanes();
    State s;
    state_init(&s, &params);
    state_place_class(&s, 7, 0, VEH_CLASS_AMBULANCE);   /* id 1 */
    state_place(&s, 10, 0);                             /* id 2 : change, cible L + 11 */
    state_place(&s, L + 9, 1);                          /* id 3 : viserait L + 11 */
    sim_step(&s);
    const Vehicle *a = by_id(&s, 2), *b = by_id(&s, 3);
    CHECK(a != NULL && a->x == L + 11, "le véhicule qui cède obtient la cellule");
    CHECK(b != NULL && b->x == L + 10 && b->v == 1, "l'autre s'arrête une case avant");
    invariants(&s);
    state_free(&s);
}

static void stress(void) {
    long changes = 0;
    for (uint64_t seed = 1; seed <= 30; seed++) {
        Params params = two_lanes();
        params.alpha = 0.8;
        params.p = 0.3;
        params.gamma = 0.1;
        params.v_inj = (int)(seed % 6);
        params.seed = seed;
        State s;
        state_init(&s, &params);
        while (s.t < 600) {
            sim_step(&s);
            invariants(&s);
            for (int i = 0; i < params_cells(&params); i++) {
                changes += s.vehicles[i].active && s.vehicles[i].displaced;
            }
        }
        state_free(&s);
    }
    CHECK(changes > 0, "aucune cession observée");
}

/* Scénario du premier test, un processus par véhicule. */
static void processes(void) {
    Params params = two_lanes();
    State s;
    state_init(&s, &params);
    Shared *shared = proc_create(&params);
    CHECK(shared != NULL, "proc_create");
    if (shared == NULL) {
        return;
    }
    const int cells[] = {0, 3, L + 1};
    for (int k = 0; k < 3; k++) {
        state_place(&s, cells[k], 0);
        CHECK(proc_place(shared, cells[k], 0) >= 0, "proc_place");
    }
    /* Écrit avant le premier go : les fils le lisent après la barrière. */
    s.vehicles[0].cls = shared->state.vehicles[0].cls = VEH_CLASS_AMBULANCE;
    for (int t = 0; t < 12; t++) {
        sim_step(&s);
        CHECK(proc_step(shared) == 0, "proc_step");
        for (int i = 0; i < params_cells(&params); i++) {
            const Vehicle *a = &s.vehicles[i], *b = &shared->state.vehicles[i];
            CHECK(a->active == b->active && (!a->active || (a->x == b->x && a->v == b->v)),
                  "t=%ld : sim et sim_proc diffèrent (emplacement %d)", s.t, i);
        }
    }
    CHECK(proc_destroy(shared) == 0, "fin (V12)");
    state_free(&s);
}

static void trace_header(int lanes, const char *expected) {
    Params params;
    params_default(&params);
    params.lanes = lanes;
    char dir[] = "/tmp/deux_voies_XXXXXX";
    CHECK(mkdtemp(dir) != NULL, "mkdtemp");
    Output out;
    CHECK(output_open(&out, dir, &params) == 0, "output_open");
    CHECK(output_close(&out) == 0, "output_close");

    char path[64], line[512] = "";
    snprintf(path, sizeof path, "%s/trace.csv", dir);
    FILE *f = fopen(path, "r");
    CHECK(f != NULL && fgets(line, sizeof line, f) != NULL && fgets(line, sizeof line, f) != NULL,
          "lecture de %s", path);
    CHECK(strcmp(line, expected) == 0, "-k %d : en-tête %s", lanes, line);
    if (f != NULL) {
        fclose(f);
    }
    remove(path);
    snprintf(path, sizeof path, "%s/compteurs.csv", dir);
    remove(path);
    rmdir(dir);
}

int main(void) {
    scenario();
    lateral();
    conflict();
    stress();
    processes();
    trace_header(1, "t,id,x,v\n");
    trace_header(2, "t,id,x,v,lane\n");
    return check_report("test_deux_voies (tâche 7)");
}
