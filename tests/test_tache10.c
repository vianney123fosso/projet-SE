/* Rôle : piétons (R29), G1 + G2 (R70), version tolérante (R71), anti-famine (R72), sim_proc.
 * Invariants vérifiés : pas de collision véhicule/piéton, conservation, K <= N - 1, progrès,
 *   attentes bornées, sim identique à sim_proc (D28).
 */
#include "check.h"
#include "modele/giratoire.h"
#include "modele/pietons.h"
#include "obs/cmdbus.h"
#include "obs/observ.h"
#include "se/proc.h"
#include <string.h>

static Params base(void) {
    Params params;
    params_default(&params);
    params.giratoire = true;
    params.lanes = 2;
    params.alpha = 0.6;
    params.p = 0.2;
    params.beta = 0.15;
    return params;
}

/* Invariants d'un état : exclusion, aucun véhicule sur une moitié occupée, conservations. */
static void check_state(const State *s) {
    for (int k = 0; k < GIR_BRANCHES; k++) {
        for (int side = 0; side < 2; side++) {
            for (int lane = 0; lane < 2; lane++) {
                CHECK(!ped_on_half(s, k, side) || s->occ[ped_cell(k, side, lane)] == CELL_FREE,
                      "collision véhicule/piéton, branche %d, t = %ld", k, s->t);
            }
        }
    }
    long waiting = 0;
    for (int f = 0; f < PED_FLOWS; f++) {
        waiting += s->ped[f].queue + s->ped[f].wave;
    }
    CHECK(s->ped_arrivals == waiting + s->ped_crossed + s->ped_lost, "conservation des piétons");
    CHECK(s->arrivals == s->entries + state_queue_total(s) + s->lost, "conservation des arrivées");
    CHECK(s->entries == s->exits + state_active_count(s), "conservation des véhicules");
}

/* Longue exécution ; renvoie la plus longue attente à la ligne d'entrée. Sous garantie, chaque
   fenêtre de 500 pas doit voir des sorties et des traversées. */
static int run(Params params, int steps, bool progress) {
    State s;
    state_init(&s, &params);
    long exits = 0, crossed = 0;
    int worst = 0;
    for (int t = 1; t <= steps && check_failures == 0; t++) {
        sim_step(&s);
        check_state(&s);
        if (params.guarantee || params.tolerant) {
            CHECK(gir_lane_count(&s, 0) < GIR_RING && gir_lane_count(&s, 1) < GIR_RING,
                  "voie d'anneau pleine à t = %d (graine %d)", t, (int)params.seed);
        }
        for (int f = 0; f < GIR_FILES; f++) {
            worst = s.entry_wait[f] > worst ? s.entry_wait[f] : worst;
        }
        if (progress && t % 500 == 0) {
            CHECK(s.exits > exits, "blocage : aucune sortie avant t = %d (graine %d, p = %g)", t,
                  (int)params.seed, params.p);
            CHECK(params.beta == 0.0 || s.ped_crossed > crossed,
                  "piétons bloqués avant t = %d (graine %d)", t, (int)params.seed);
            exits = s.exits;
            crossed = s.ped_crossed;
        }
    }
    state_free(&s);
    return worst;
}

static void test_safety(void) {
    for (int mask = 0; mask < 16; mask++) {
        if ((mask & 3) == 3) {
            continue;   /* garantie et tolérante s'excluent (tâche 11) */
        }
        Params params = base();
        params.guarantee = mask & 1;
        params.tolerant = mask & 2;
        params.antifamine = mask & 4;
        params.rule_c3 = mask & 8;
        params.ring_priority = mask & 1;
        params.exit_lap = mask & 2;
        params.fold_lap = mask & 4;
        params.alpha = 1.0;
        run(params, 1500, false);
    }
}

static void test_guarantee(void) {
    for (uint64_t seed = 1; seed <= 5; seed++) {
        for (int k = 0; k < 2; k++) {
            Params params = base();
            params.guarantee = true;
            params.alpha = 1.0;
            params.p = k == 0 ? 0.2 : 0.5;
            params.seed = seed;
            run(params, 3000, true);                 /* témoin + G1 + G2 */
            params.ring_priority = true;
            params.antifamine = true;
            run(params, 3000, true);                 /* réglage de la soutenance */
        }
    }
}

/* Vague de S vers E arrêtée au milieu : la moitié E est tenue par un véhicule à l'arrêt. */
static void test_tolerant(bool tolerant) {
    Params params = base();
    params.alpha = 0.0;
    params.beta = 0.0;
    params.p = 0.0;
    params.tolerant = tolerant;
    State s;
    state_init(&s, &params);
    /* Deux véhicules arrêtés en file : le premier à la ligne, retenu par l'anneau plein. */
    for (int pos = 0; pos < GIR_RING; pos++) {
        int i = state_place(&s, gir_ring_cell(0, pos), 0);
        s.vehicles[i].dest = 1;
    }
    params.exit_lap = false;
    for (int lane = 0; lane < 2; lane++) {
        int a = state_place(&s, ped_cell(0, PED_SIDE_E, lane) + 1, 0);
        int b = state_place(&s, ped_cell(0, PED_SIDE_E, lane), 0);
        s.vehicles[a].dest = s.vehicles[b].dest = 2;
    }
    s.ped[0] = (PedFlow){.wave = 1, .half = 1, .timer = 1};
    s.ped_arrivals = 1;
    for (int t = 0; t < 10; t++) {
        ped_compute(&s, 0);
        gir_controls(&s);
    }
    if (tolerant) {
        CHECK(s.ped[0].half == 0 && s.ped[0].queue == 1, "la vague bloquée doit se retirer");
        CHECK(!(s.gate[ped_cell(0, PED_SIDE_S, 0)] & GATE_PED), "sortie rouverte");
    } else {
        CHECK(s.ped[0].half == 1, "au témoin la vague reste bloquée");
        CHECK(s.gate[ped_cell(0, PED_SIDE_S, 0)] & GATE_PED, "sortie fermée");
    }
    state_free(&s);
}

static void test_antifamine(void) {
    for (uint64_t seed = 1; seed <= 3; seed++) {
        Params params = base();
        params.guarantee = true;
        params.ring_priority = true;
        params.antifamine = true;
        params.alpha = 1.0;
        params.beta = 0.5;
        params.seed = seed;
        int worst = run(params, 5000, true);
        CHECK(worst <= 20 * ENTRY_TOKEN_ME, "attente à l'entrée : %d pas", worst);

        State s;
        state_init(&s, &params);
        for (int t = 0; t < 3000; t++) {
            sim_step(&s);
            for (int f = 0; f < PED_FLOWS; f++) {
                CHECK(s.ped[f].wave <= PED_QUOTA_MP, "vague de %d > M_p", s.ped[f].wave);
            }
        }
        state_free(&s);
    }
}

static void test_equivalence(int mask) {
    Params params = base();
    params.guarantee = mask & 1;
    params.tolerant = mask & 2;
    params.antifamine = mask & 4;
    params.rule_c3 = mask & 8;
    params.ring_priority = true;
    params.alpha = 0.9;
    State s;
    state_init(&s, &params);
    Shared *shared = proc_create(&params);
    CHECK(shared != NULL && proc_start(shared) == 0, "sim_proc");
    if (shared == NULL) {
        return;
    }
    static Observation a, b;
    for (int t = 0; t < 400 && check_failures == 0; t++) {
        sim_step(&s);
        CHECK(proc_step(shared) == 0, "proc_step");
        obs_build(&a, &s, 0);
        obs_build(&b, &shared->state, 0);
        CHECK(memcmp(&a, &b, sizeof a) == 0, "divergence à t = %d (masque %d)", t + 1, mask);
    }
    CHECK(proc_destroy(shared) == 0, "fin");
    state_free(&s);
}

static void test_commands(void) {
    Params params = base();
    bool *flags[] = {&params.guarantee, &params.tolerant, &params.antifamine, &params.rule_c3};
    for (int k = 0; k < 4; k++) {
        CmdMsg msg = {CMD_SET_GARANTIE + k, 0, 1.0};
        CHECK(cmd_apply(&params, &msg) && *flags[k], "commande %s", cmd_name(msg.type));
    }
    CmdMsg beta = {CMD_SET_BETA, 0, 2.0};
    CHECK(cmd_apply(&params, &beta) && params.beta == 1.0, "beta borné à 1");
    params_default(&params);
    CHECK(!cmd_apply(&params, &beta), "piétons refusés hors giratoire");
}

int main(void) {
    test_commands();
    test_safety();
    test_guarantee();
    test_tolerant(false);
    test_tolerant(true);
    test_antifamine();
    static const int masks[] = {0, 5, 10, 14};   /* jamais garantie et tolérante ensemble */
    for (int k = 0; k < 4; k++) {
        test_equivalence(masks[k]);
    }
    return check_report("test_tache10");
}
