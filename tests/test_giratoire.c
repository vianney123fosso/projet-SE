/* Rôle : géométrie, invariants et interrupteurs du giratoire.
 * Décisions : R21, R24, R25, R67, R68, R74.
 * Invariants vérifiés : V1, V3, conservation, destination différente de l'origine.
 */
#include "check.h"
#include "modele/giratoire.h"
#include <assert.h>
#include <string.h>

static Params base(void) {
    Params params;
    params_default(&params);
    params.giratoire = true;
    params.lanes = 2;
    params.alpha = 0.0;
    return params;
}

static int place(State *s, int x, int v, int dest) {
    int i = state_place(s, x, v);
    s->vehicles[i].dest = dest;
    return i;
}

static void test_geometry(void) {
    Params params = base();
    State s;
    state_init(&s, &params);
    const Graph *g = &s.graph;
    CHECK(GIR_BRANCHES == 4 && GIR_S == 10 && GIR_RING == 40, "n, s, N");
    CHECK(BRANCH_LEN_IN == 20 && BRANCH_LEN_OUT == 20, "L_e, L_s");
    CHECK(g->cell_count == 400 && g->cell_count <= MAX_CELLS && g->branches == 4, "cellules");
    int exits = 0;
    for (int c = 0; c < g->cell_count; c++) {
        const Cell *cell = &g->cells[c];
        if (cell->alt_next >= 0) {
            exits++;
            CHECK(cell->type == CELL_RING && cell->lane == 0, "sortie hors voie extérieure");
        }
    }
    CHECK(exits == 4, "4 sorties, %d", exits);
    for (int k = 0; k < 4; k++) {
        for (int lane = 0; lane < 2; lane++) {
            int last = gir_entry_cell(2 * k + lane, BRANCH_LEN_IN - 1);
            CHECK(g->cells[last].next == gir_ring_cell(lane, gir_entry_pos(k)), "raccordement");
        }
    }
    state_free(&s);
}

static void test_random(bool priority, bool exit_lap, bool fold_lap, double alpha, uint64_t seed) {
    Params params = base();
    params.ring_priority = priority;
    params.exit_lap = exit_lap;
    params.fold_lap = fold_lap;
    params.alpha = alpha;
    params.p = 0.2;
    params.seed = seed;
    State s;
    state_init(&s, &params);
    for (int t = 0; t < 2000 && check_failures == 0; t++) {
        sim_step(&s);
        for (int k = 0; k < s.entered_count; k++) {
            const Vehicle *car = &s.vehicles[s.entered[k]];
            int branch = s.graph.cells[car->x].branch;
            CHECK(car->dest >= 0 && car->dest < 4 && car->dest != branch, "destination (R21)");
            CHECK((s.graph.cells[car->x].lane == 1) == ((car->dest - branch + 4) % 4 >= 2),
                  "file selon la destination (R23)");
        }
        bool used[MAX_CELLS] = {false};
        for (int i = 0; i < GIR_CELLS; i++) {
            const Vehicle *car = &s.vehicles[i];
            if (car->active) {
                CHECK(!used[car->x], "collision (V1) à t = %ld", s.t);
                used[car->x] = true;
                CHECK(car->v >= 0 && car->v <= params.v_max, "vitesse (V3)");
            }
        }
        CHECK(s.arrivals == s.entries + state_queue_total(&s) + s.lost, "conservation des arrivées");
        CHECK(s.entries == s.exits + state_active_count(&s), "conservation des véhicules");
    }
    CHECK(s.exits > 0, "aucune sortie");
    state_free(&s);
}

/* Entrant et véhicule de l'anneau qui convoitent les mêmes cellules (R24). */
static void test_priority(bool priority) {
    Params params = base();
    params.ring_priority = priority;
    State s;
    state_init(&s, &params);
    int entrant = place(&s, gir_entry_cell(0, BRANCH_LEN_IN - 1), 1, 2);
    int ring = place(&s, gir_ring_cell(0, 38), 3, 2);
    sim_step(&s);
    int in = s.vehicles[entrant].x, x = s.vehicles[ring].x;
    if (priority) {
        CHECK(in == gir_entry_cell(0, BRANCH_LEN_IN - 1), "l'entrant cède : %d", in);
        CHECK(x == gir_ring_cell(0, 2), "l'anneau passe : %d", x);
    } else {
        CHECK(in == gir_ring_cell(0, 2), "au témoin l'entrant passe : %d", in);
        CHECK(x == gir_ring_cell(0, 0), "au témoin l'anneau s'arrête : %d", x);
    }
    state_free(&s);
}

/* Première cellule de sortie occupée par un véhicule à l'arrêt (R25). */
static void test_exit(bool lap) {
    Params params = base();
    params.exit_lap = lap;
    State s;
    state_init(&s, &params);
    int car = place(&s, gir_ring_cell(0, gir_exit_pos(2)), 0, 2);
    place(&s, gir_exit_cell(4, 0), 0, 2);
    sim_step(&s);
    CHECK(s.vehicles[car].x == gir_ring_cell(0, gir_exit_pos(2) + (lap ? 1 : 0)), "sortie %d : %d",
          lap, s.vehicles[car].x);
    state_free(&s);
}

/* Rabattement empêché par un voisin, puis possible (R68). */
static void test_fold(bool lap, bool blocked) {
    Params params = base();
    params.fold_lap = lap;
    State s;
    state_init(&s, &params);
    int car = place(&s, gir_ring_cell(1, gir_exit_pos(2)), 0, 2);
    if (blocked) {
        place(&s, gir_ring_cell(0, gir_exit_pos(2)), 0, 3);
    }
    sim_step(&s);
    int want = !blocked ? gir_ring_cell(0, gir_exit_pos(2))   /* décalage, puis sortie */
               : gir_ring_cell(1, gir_exit_pos(2) + (lap ? 1 : 0));
    if (blocked) {
        CHECK(s.vehicles[car].x == want, "rabattement %d : %d", lap, s.vehicles[car].x);
    } else {
        CHECK(s.graph.cells[s.vehicles[car].x].type != CELL_RING ||
                  s.graph.cells[s.vehicles[car].x].lane == 0,
              "rabattement possible non fait");
    }
    state_free(&s);
}

int main(void) {
    test_geometry();
    for (int on = 0; on <= 1; on++) {
        test_priority(on);
        test_exit(on);
        test_fold(on, true);
        test_fold(on, false);
    }
    for (int mask = 0; mask < 8; mask++) {
        test_random(mask & 1, mask & 2, mask & 4, 0.1, 1);
        test_random(mask & 1, mask & 2, mask & 4, 0.9, 7);
    }
    return check_report("test_giratoire");
}
