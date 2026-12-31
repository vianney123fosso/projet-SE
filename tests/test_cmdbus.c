/* Rôle : canal de commande et application des réglages.
 * Décisions : R65, D26, D28.
 * Invariants vérifiés : lecture non bloquante, bornes, sim identique à sim_proc.
 */
#include "check.h"
#include "modele/sim.h"
#include "obs/cmdbus.h"
#include "obs/observ.h"
#include "se/proc.h"
#include <math.h>
#include <string.h>

static Params gir(void) {
    Params params;
    params_default(&params);
    params.giratoire = true;
    params.lanes = 2;
    params.alpha = 0.6;
    params.p = 0.2;
    return params;
}

static bool apply(Params *params, int type, double value) {
    CmdMsg msg = {type, 0, value};
    return cmd_apply(params, &msg);
}

static void test_pipe(void) {
    int fds[2];
    CHECK(cmd_open(fds) == 0, "cmd_open");
    CmdMsg msg;
    CHECK(!cmd_receive(fds[0], &msg), "tube vide : sans attendre");
    CHECK(cmd_send(fds[1], CMD_SET_P, 0.5) && cmd_send(fds[1], CMD_STOP, 0), "envoi");
    CHECK(cmd_receive(fds[0], &msg) && msg.type == CMD_SET_P && msg.value == 0.5, "réception");
    CHECK(cmd_receive(fds[0], &msg) && msg.type == CMD_STOP, "ordre conservé");
    int sent = 0;
    while (sent < 100000 && cmd_send(fds[1], CMD_SET_P, 0.1)) {
        sent++;
    }
    CHECK(sent > 0 && sent < 100000, "tube plein : sans attendre");
    cmd_close(fds[0]);
    CHECK(!cmd_send(fds[1], CMD_STOP, 0), "lecteur parti : échec sans SIGPIPE");
    cmd_close(fds[1]);
}

static void test_bounds(void) {
    Params params = gir();
    CHECK(apply(&params, CMD_SET_ALPHA, 2.0) && params.alpha == 1.0, "alpha borné à 1");
    CHECK(apply(&params, CMD_SET_P, -1.0) && params.p == 0.0, "p borné à 0");
    CHECK(!apply(&params, CMD_SET_P, NAN), "NaN refusé");
    CHECK(apply(&params, CMD_SET_QMAX, 1e9) && params.queue_max == GIR_QUEUE_MAX, "q_max");
    CHECK(apply(&params, CMD_SET_GAMMA, 0.5) && params.gamma == 0.25,
          "gamma giratoire borné à 0.25");
    CHECK(apply(&params, CMD_SET_PRIO_AMB, 0) && !params.priority, "priorité ambulance");
    CHECK(apply(&params, CMD_INJECT_AMB, 0) && params.pending_amb == 1, "injection");
    CHECK(!apply(&params, 99, 0.0), "type inconnu");
    CHECK(apply(&params, CMD_SET_EXIT_LAP, 1) && params.exit_lap, "sortie");
    params_default(&params);
    CHECK(!apply(&params, CMD_SET_RING_PRIORITY, 1), "réglage du giratoire sur route");
}

/* G1 strict et tolérante s'excluent (tâche 11). */
static void test_exclusion(void) {
    Params params = gir();
    CHECK(apply(&params, CMD_SET_GARANTIE, 1) && params.guarantee && !params.tolerant, "garantie");
    CHECK(apply(&params, CMD_SET_TOLERANTE, 1) && params.tolerant && !params.guarantee,
          "tolérante coupe garantie");
    CHECK(apply(&params, CMD_SET_GARANTIE, 0) && params.tolerant, "coupure sans effet croisé");
    CHECK(apply(&params, CMD_SET_GARANTIE, 1) && params.guarantee && !params.tolerant,
          "garantie coupe tolérante");
    params_check(&params);
}

/* Réduire Q_max ne retire personne de la file. */
static void test_queue_reduction(void) {
    Params params = gir();
    params.alpha = 1.0;
    params.queue_max = 20;
    State s;
    state_init(&s, &params);
    for (int t = 0; t < 200; t++) {
        sim_step(&s);
    }
    int before = state_queue_total(&s);
    long lost = s.lost;
    apply(&params, CMD_SET_QMAX, 0);
    sim_step(&s);
    CHECK(state_queue_total(&s) <= before && state_queue_total(&s) >= before - GIR_FILES,
          "file conservée : %d puis %d", before, state_queue_total(&s));
    CHECK(s.lost >= lost, "pertes");
    CHECK(s.arrivals == s.entries + state_queue_total(&s) + s.lost, "conservation");
    state_free(&s);
}

/* Les mêmes commandes aux mêmes pas donnent les mêmes observations (D28). */
static void test_equivalence(void) {
    Params params = gir();
    State s;
    state_init(&s, &params);
    Shared *shared = proc_create(&params);
    CHECK(shared != NULL && proc_start(shared) == 0, "sim_proc");
    if (shared == NULL) {
        return;
    }
    static Observation a, b;
    for (int t = 0; t < 300 && check_failures == 0; t++) {
        if (t % 50 == 25) {
            const int types[] = {CMD_SET_RING_PRIORITY, CMD_SET_ALPHA, CMD_SET_EXIT_LAP,
                                 CMD_SET_QMAX, CMD_SET_FOLD_LAP, CMD_SET_P};
            const double values[] = {1, 0.9, 1, 3, 1, 0.4};
            apply(&params, types[t / 50], values[t / 50]);
            apply(&shared->params, types[t / 50], values[t / 50]);
        }
        sim_step(&s);
        CHECK(proc_step(shared) == 0, "proc_step");
        obs_build(&a, &s, 0);
        obs_build(&b, &shared->state, 0);
        CHECK(memcmp(&a, &b, sizeof a) == 0, "divergence à t = %d", t + 1);
    }
    CHECK(a.switches == 7 && a.queue_max == 3 && a.p == 0.4, "réglages dans l'observation");
    CHECK(proc_destroy(shared) == 0, "fin");
    state_free(&s);
}

/* Réinitialisation (tâche 12) : fils arrêtés et attendus, puis même suite qu'un lancement neuf. */
static void test_reset(void) {
    Params params = gir();
    params.beta = 0.15;
    static Observation a, b;
    Shared *shared = proc_create(&params);
    CHECK(shared != NULL && proc_start(shared) == 0, "sim_proc");
    if (shared == NULL) {
        return;
    }
    for (int t = 0; t < 120; t++) {
        CHECK(proc_step(shared) == 0, "proc_step");
    }
    CHECK(shared->alive > 0, "des véhicules avant la réinitialisation");
    CHECK(proc_reset(shared) == 0, "proc_reset");
    CHECK(shared->alive == 0 && shared->state.t == 0, "aucun véhicule, t = 0");
    State s;
    state_init(&s, &params);
    for (int t = 0; t < 120 && check_failures == 0; t++) {
        sim_step(&s);
        CHECK(proc_step(shared) == 0, "proc_step après");
        obs_build(&a, &s, 0);
        obs_build(&b, &shared->state, 0);
        CHECK(memcmp(&a, &b, sizeof a) == 0, "divergence à t = %d", t + 1);
    }
    CHECK(proc_destroy(shared) == 0, "fin sans zombie");
    state_free(&s);
}

int main(void) {
    test_reset();
    test_pipe();
    test_bounds();
    test_exclusion();
    test_queue_reduction();
    test_equivalence();
    return check_report("test_cmdbus");
}
