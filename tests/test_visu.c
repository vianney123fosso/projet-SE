#define _POSIX_C_SOURCE 200809L /* mkdtemp, truncate avec -std=c11 */

#include "check.h"
#include "obs/feed.h"
#include "layout.h"
#include "modele/giratoire.h"
#include "modele/pietons.h"
#include "source.h"
#include "timeline.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "dashboard.h"
#include <unistd.h>

/* G3, G4 : modules de visu sans bibliothèque graphique (source, chronologie, mise en page). */

static bool near(float a, double b) {
    return fabs((double)a - b) < 1e-3;
}

/* V5 (L = 10, v_max = 3), comme dans test_observ.c. */
static void record_v5(const char *dir, const char *path, int cause) {
    Params params;
    params_default(&params);
    params.road_length = 10;
    params.v_max = 3;
    params.alpha = 0.0;
    State state;
    state_init(&state, &params);
    state_place(&state, 5, 2);
    state_place(&state, 3, 2);
    state_place(&state, 0, 0);
    grid_rebuild(&state);

    Feed feed;
    Options options = {.dir = dir, .record = path, .consumer = NULL};
    if (feed_open(&feed, &params, &options) != 0) {
        exit(1);
    }
    feed_publish(&feed, &state, 0);
    for (int t = 0; t < 2; t++) {
        sim_step(&state);
        feed_publish(&feed, &state, 0);
    }
    CHECK(feed_close(&feed, cause) == 0, "enregistrement de V5");
    state_free(&state);
}

static void test_source(void) {
    char dir[] = "/tmp/test_visu_XXXXXX";
    if (mkdtemp(dir) == NULL) {
        perror("mkdtemp");
        exit(1);
    }
    char path[64];
    snprintf(path, sizeof path, "%s/v5.obs", dir);
    Source source;
    Observation obs;

    record_v5(dir, path, OBS_END_FAULT);
    CHECK(source_load(&source, path) == SOURCE_COMPLETE, "V5 : lecture");
    CHECK(source.count == 3 && source.topo.cell_count == 10, "V5 : %ld observations", source.count);
    CHECK(source.end_cause == OBS_END_FAULT, "cause de fin : %d", source.end_cause);
    /* Accès dans le désordre : la chronologie recule aussi. */
    static const int expected[3][4] = {{3, 5, 3, 0}, {3, 8, 4, 1}, {2, 6, 3, 0}};
    static const int order[] = {2, 0, 1, 0};
    for (int k = 0; k < 4; k++) {
        int t = order[k];
        source_get(&source, t, &obs);
        CHECK(obs.t == t && obs.count == expected[t][0], "V5 : observation %d", t);
        for (int i = 0; i < obs.count; i++) {
            CHECK(obs.vehicles[i].cell == expected[t][i + 1], "V5 : t = %d, véhicule %d", t, i);
        }
    }
    source_free(&source);

    /* Tronqué : le marqueur en moins, puis la dernière observation coupée. */
    const off_t full = sizeof(ObsTopology) + 4 * OBS_HEADER_SIZE + 8 * sizeof(ObsVehicle);
    CHECK(truncate(path, full - (off_t)OBS_HEADER_SIZE) == 0, "coupure");
    CHECK(source_load(&source, path) == SOURCE_TRUNCATED, "sans marqueur");
    CHECK(source.count == 3 && source.end_cause == OBS_END_NONE, "contenu lu sans marqueur");
    source_free(&source);
    CHECK(truncate(path, full - (off_t)OBS_HEADER_SIZE - 8) == 0, "coupure");
    CHECK(source_load(&source, path) == SOURCE_TRUNCATED, "observation coupée");
    CHECK(source.count == 2 && source.has_topology, "contenu lu avant la coupure");
    source_free(&source);
    CHECK(truncate(path, 100) == 0, "coupure");
    CHECK(source_load(&source, path) == SOURCE_TRUNCATED && !source.has_topology, "topologie coupée");
    source_free(&source);

    FILE *file = fopen(path, "wb");
    fputs("pas un enregistrement", file);
    fclose(file);
    CHECK(source_load(&source, path) == SOURCE_INVALID && source.error != NULL, "fichier invalide");
    source_free(&source);
    unlink(path);
    CHECK(source_load(&source, path) == SOURCE_INVALID, "fichier absent");
    source_free(&source);
    rmdir(dir);
}

static void test_timeline(void) {
    Timeline timeline;
    timeline_init(&timeline, 10);
    CHECK(timeline.current == 0 && !timeline.playing, "départ");
    timeline_step(&timeline, -1);
    CHECK(timeline.current == 0, "recul borné au début");
    timeline_step(&timeline, 1);
    timeline_step(&timeline, 1);
    timeline_step(&timeline, -1);
    CHECK(timeline.current == 1, "avance et recul : %ld", timeline.current);
    timeline_last(&timeline);
    CHECK(timeline.current == 9 && timeline_at_end(&timeline), "fin");
    timeline_step(&timeline, 1);
    CHECK(timeline.current == 9, "avance bornée à la fin");
    timeline_first(&timeline);
    CHECK(timeline.current == 0, "retour au début");

    CHECK(timeline_speed(&timeline) == 5, "vitesse par défaut");
    timeline_advance(&timeline, 1.0);
    CHECK(timeline.current == 0, "en pause, rien n'avance");
    timeline_toggle(&timeline);
    for (int k = 0; k < 10; k++) {
        timeline_advance(&timeline, 0.1);   /* 10 × 0,1 s à 5 pas/s */
    }
    CHECK(timeline.current == 4 || timeline.current == 5, "1 s de lecture : %ld", timeline.current);
    timeline_step(&timeline, 1);
    CHECK(!timeline.playing, "un pas met en pause");
    timeline_toggle(&timeline);
    timeline_advance(&timeline, 100.0);
    CHECK(timeline.current == 9 && !timeline.playing, "la lecture s'arrête à la fin");
    timeline_toggle(&timeline);
    CHECK(timeline.current == 0 && timeline.playing, "relance depuis le début");

    for (int k = 0; k < 10; k++) {
        timeline_change_speed(&timeline, 1);
    }
    CHECK(timeline_speed(&timeline) == 60, "vitesse maximale");
    for (int k = 0; k < 10; k++) {
        timeline_change_speed(&timeline, -1);
    }
    CHECK(timeline_speed(&timeline) == 1, "vitesse minimale");

    timeline_init(&timeline, 0);
    timeline_toggle(&timeline);
    timeline_step(&timeline, 1);
    timeline_last(&timeline);
    timeline_advance(&timeline, 1.0);
    CHECK(timeline.current == 0 && !timeline.playing, "aucune observation");
}

/* Une image de visu en direct : lit ce que demande la chronologie, dans la limite de available. */
static void feed(Timeline *timeline, long *available) {
    for (long n = timeline_take_wanted(timeline); n > 0 && *available > 0; n--) {
        long count = timeline->count + 1;
        timeline_extend(timeline, count > 5 ? count - 5 : 0, count);   /* cinq gardées */
        (*available)--;
    }
}

static void test_timeline_live(void) {
    Timeline timeline;
    long available = 100;
    timeline_init_live(&timeline);
    feed(&timeline, &available);
    CHECK(timeline.count == 1 && timeline.current == 0 && timeline.playing, "direct : état initial");
    timeline_advance(&timeline, 1.0);
    feed(&timeline, &available);
    CHECK(timeline.count == 6 && timeline.current == 5 && timeline.first == 1, "1 s à 5 pas/s : %ld",
          timeline.count);

    timeline_toggle(&timeline);
    timeline_advance(&timeline, 10.0);
    feed(&timeline, &available);
    CHECK(timeline.count == 6 && available == 94, "en pause, rien n'est lu");
    timeline_step(&timeline, -2);
    feed(&timeline, &available);
    CHECK(timeline.current == 3 && available == 94, "recul dans l'historique");
    timeline_step(&timeline, 1);
    feed(&timeline, &available);
    CHECK(timeline.current == 4 && available == 94, "avance dans l'historique");
    timeline_step(&timeline, 1);
    timeline_step(&timeline, 1);
    timeline_step(&timeline, 1);
    feed(&timeline, &available);
    CHECK(timeline.current == 7 && available == 92, "deux pas de plus que l'historique : %ld", available);
    timeline_step(&timeline, -100);
    CHECK(timeline.current == timeline.first && timeline.first == 3, "recul borné à la plus ancienne");
    timeline_last(&timeline);
    feed(&timeline, &available);
    CHECK(timeline.current == 7 && available == 92, "Fin : la plus récente déjà lue");

    /* Simulation plus lente que la lecture : pas de rattrapage ensuite. */
    available = 0;
    timeline_toggle(&timeline);
    timeline_advance(&timeline, 2.0);
    feed(&timeline, &available);
    CHECK(timeline.current == 7 && timeline.playing && !timeline_at_end(&timeline), "tampon vide");
    available = 50;
    feed(&timeline, &available);
    CHECK(available == 50, "demande non satisfaite abandonnée");

    timeline_close(&timeline);
    CHECK(timeline_at_end(&timeline) && !timeline.playing, "fin de la simulation");
    timeline_step(&timeline, 1);
    feed(&timeline, &available);
    CHECK(timeline.current == 7 && available == 50, "rien après la fin");
    timeline_toggle(&timeline);
    CHECK(timeline.current == 3 && timeline.playing, "relance depuis la plus ancienne");

    timeline_init_live(&timeline);
    available = 3;
    timeline_step(&timeline, 2);
    feed(&timeline, &available);
    timeline_restart(&timeline);
    timeline_extend(&timeline, 0, 1);
    CHECK(timeline.current == 0 && timeline.count == 1 && !timeline.playing, "réinitialisation");
}

static void test_layout(void) {
    Params params;
    params_default(&params);
    params.giratoire = true;
    params.lanes = 2;
    static ObsTopology topo;
    topology_build(&topo, &params);
    Pose pose;
    /* Voie extérieure à r = 250, intérieure à r = 182 ; sens trigonométrique. */
    layout_cell(&topo, gir_ring_cell(0, 0), &pose);
    CHECK(near(hypotf(pose.x - 750, pose.y - 500), 250), "rayon extérieur");
    layout_cell(&topo, gir_ring_cell(1, 10), &pose);
    CHECK(near(hypotf(pose.x - 750, pose.y - 500), 182) && pose.y < 500, "intérieure, au nord");
    /* Passages piétons à 338 du centre ; on roule à droite. */
    layout_cell(&topo, ped_cell(0, PED_SIDE_E, 0), &pose);
    CHECK(near(pose.x, 1088) && near(pose.y, 419), "entrée Est : %g %g", pose.x, pose.y);
    layout_cell(&topo, ped_cell(0, PED_SIDE_S, 0), &pose);
    CHECK(near(pose.x, 1088) && near(pose.y, 581), "sortie Est : %g %g", pose.x, pose.y);

    /* Route : la voie 0 (droite du conducteur) est en bas, les rangées sont de 30 cases. */
    params_default(&params);
    params.lanes = 2;
    params.road_length = 60;
    topology_build(&topo, &params);
    Pose left;
    layout_cell(&topo, 0, &pose);
    layout_cell(&topo, 60, &left);
    CHECK(near(pose.x, 25) && pose.y > left.y && near(pose.length, 44), "route, case 0");
    layout_cell(&topo, 30, &pose);
    CHECK(near(pose.x, 25) && near(pose.y, 670), "route, deuxième rangée : %g %g", pose.x, pose.y);
}

/* Deux rectangles orientés se recouvrent-ils (axes séparateurs) ? Marge : 0,5 unité. */
static bool overlap(const Pose *a, const Pose *b) {
    const Pose *p[2] = {a, b};
    for (int k = 0; k < 4; k++) {
        float angle = p[k / 2]->angle * 3.14159265f / 180.0f + (float)(k % 2) * 1.57079633f;
        float ux = cosf(angle), uy = sinf(angle);
        float half = 0.0f;
        for (int j = 0; j < 2; j++) {
            float c = p[j]->angle * 3.14159265f / 180.0f;
            half += p[j]->length / 2 * fabsf(cosf(c) * ux + sinf(c) * uy) +
                    p[j]->width / 2 * fabsf(-sinf(c) * ux + cosf(c) * uy);
        }
        if (fabsf((b->x - a->x) * ux + (b->y - a->y) * uy) > half - 0.5f) {
            return false;
        }
    }
    return true;
}

/* Recouvrements entre les véhicules présents à t - 1 et t, aux fractions données du pas. */
static void overlaps(const Params *params, int steps, const char *name) {
    static ObsTopology topo;
    static Observation obs[2];
    static Pose pose[MAX_VEHICLES];
    topology_build(&topo, params);
    Params local = *params;
    State state;
    state_init(&state, &local);
    state_start(&state);
    obs_build(&obs[0], &state, 0);
    long at_rest = 0, moving = 0, deadlocks = 0;
    for (int t = 1; t <= steps; t++) {
        sim_step(&state);
        const Observation *prev = &obs[(t - 1) % 2];
        Observation *cur = &obs[t % 2];
        obs_build(cur, &state, 0);
        deadlocks += cur->inner_cycle;
        for (int q = 1; q <= 4; q++) {
            int n = 0;
            for (int k = 0, j = 0; k < cur->count; k++) {
                while (j < prev->count && prev->vehicles[j].id < cur->vehicles[k].id) {
                    j++;
                }
                const ObsVehicle *old =
                    j < prev->count && prev->vehicles[j].id == cur->vehicles[k].id
                        ? &prev->vehicles[j] : NULL;
                layout_vehicle(&topo, old, &cur->vehicles[k], (float)q / 4, &pose[n++]);
            }
            for (int a = 0; a < n; a++) {
                for (int b = a + 1; b < n; b++) {
                    if (overlap(&pose[a], &pose[b])) {
                        *(q == 4 ? &at_rest : &moving) += 1;
                    }
                }
            }
        }
    }
    printf("chevauchements %s : %ld aux pas, %ld entre les pas (%d pas, %ld en interblocage)\n",
           name, at_rest, moving, steps, deadlocks);
    state_free(&state);
    CHECK(at_rest == 0, "%s : recouvrement à l'arrêt sur un pas", name);
    /* Entre deux pas, quelques frôlements d'une image restent (un par scénario au plus). */
    CHECK(moving <= 1, "%s : %ld recouvrements entre les pas", name, moving);
}

static void test_overlaps(void) {
    Params params;
    params_default(&params);
    params.giratoire = true;
    params.lanes = 2;
    params.alpha = 0.7;
    params.ring_priority = params.exit_lap = params.fold_lap = true;
    params.guarantee = params.antifamine = true;
    params.beta = 0.15;
    overlaps(&params, 1000, "fluide");
    params.alpha = 0.8;
    params.p = 0.15;
    params.beta = 0.3;
    params.exit_lap = params.fold_lap = params.guarantee = params.antifamine = false;
    overlaps(&params, 1000, "saturation");
    params.alpha = 0.7;
    params.p = 0.2;
    params.beta = 0.0;
    params.ring_priority = false;
    overlaps(&params, 1000, "temoin");
    params_default(&params);
    params.lanes = 2;
    params.road_length = 60;
    params.alpha = 1.0;
    params.v_inj = 5;
    params.p = 0.3;
    params.gamma = 0.05;
    overlaps(&params, 1000, "route");
}

static void test_phrase(void) {
    static ObsTopology topo;
    static Observation obs;
    Params params;
    params_default(&params);
    params.giratoire = true;
    params.lanes = 2;
    topology_build(&topo, &params);
    char text[128];
    dashboard_phrase(&topo, &obs, text, sizeof text);
    CHECK(strcmp(text, "Le trafic est fluide") == 0, "%s", text);
    obs.count = 2;
    for (int k = 0; k < 2; k++) {
        obs.vehicles[k].cell = gir_entry_cell(2 * (k == 0 ? 0 : 3), BRANCH_LEN_IN - 1);
        obs.vehicles[k].flags = VEH_ST_FAMINE << OBS_VEH_STATE_SHIFT;
    }
    dashboard_phrase(&topo, &obs, text, sizeof text);
    CHECK(strcmp(text, "Famine sur les entrées Est et Sud") == 0, "%s", text);
}

/* Les préréglages sont acceptés par le parent et reconnus dans l'observation. */
static void test_presets(void) {
    static Source source;
    Params params;
    params_default(&params);
    params.giratoire = true;
    params.lanes = 2;
    int fds[2];
    CHECK(cmd_open(fds) == 0, "cmd_open");
    source.live = true;
    source.cmd_fd = fds[1];
    for (int preset = 0; preset < PRESET_COUNT; preset++) {
        Controls controls = {0};
        preset_apply(&controls, &source, preset);
        CmdMsg msg;
        int resets = 0;
        while (cmd_receive(fds[0], &msg)) {
            if (msg.type == CMD_RESET) {
                resets++;
            } else {
                CHECK(cmd_apply(&params, &msg), "réglage %s refusé", cmd_name(msg.type));
            }
        }
        CHECK(resets == 1, "préréglage %d : %d réinitialisation", preset, resets);
        State state;
        state_init(&state, &params);
        static Observation obs;
        obs_build(&obs, &state, 0);
        Controls empty = {0};
        CHECK(preset_match(&empty, &obs) == preset, "préréglage %d non reconnu", preset);
        state_free(&state);
    }
    cmd_close(fds[0]);
    cmd_close(fds[1]);
}

/* Mesures et réglages du tableau de bord (tâche 9), sur V5 relu. */
static void test_dashboard(void) {
    record_v5(".", "test_dashboard.obs", OBS_END_NORMAL);
    Source source;
    CHECK(source_load(&source, "./test_dashboard.obs") == SOURCE_COMPLETE, "relecture");
    Metrics m;
    metrics_at(&source, source.count - 1, &m);
    CHECK(m.occupancy > 0 && m.occupancy <= 1 && m.speed >= 0 && m.exit_rate >= 0, "mesures");
    Controls controls = {0};
    Observation obs;
    source_get(&source, 0, &obs);
    CHECK(!source_send(&source, CMD_SET_P, 0.5), "relecture : aucune commande");
    controls_change(&controls, &source, &obs, CMD_SET_P, 1);
    CHECK(!controls.pending[CMD_SET_P] && controls_value(&controls, &obs, CMD_SET_P) == obs.p,
          "relecture : valeur inchangée");
    CHECK(controls_next(&source.topo, CMD_SET_ALPHA, 0.98, 1) == 1.0, "α borné");
    CHECK(controls_next(&source.topo, CMD_SET_QMAX, 0, -1) == 0.0, "Q_max borné");
    CHECK(!controls_available(&source.topo, CMD_SET_RING_PRIORITY), "route sans interrupteur");
    source_free(&source);
    remove("./test_dashboard.obs");
}

/* Avec un argument : enregistre seulement V5 dans ce fichier, pour le contrôle visuel. */
int main(int argc, char **argv) {
    if (argc == 2) {
        record_v5(".", argv[1], OBS_END_NORMAL);
        return check_failures == 0 ? 0 : 1;
    }
    test_source();
    test_timeline();
    test_timeline_live();
    test_layout();
    test_dashboard();
    test_phrase();
    test_presets();
    test_overlaps();
    return check_report("test_visu (G3, G4)");
}
