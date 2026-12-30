#define _POSIX_C_SOURCE 200809L /* mkdtemp, truncate avec -std=c11 */

#include "check.h"
#include "obs/feed.h"
#include "layout.h"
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
}

static void test_layout(void) {
    Params params;
    params_default(&params);
    params.road_length = 10;
    ObsTopology topo;
    Layout layout;

    /* Route de 10 cellules dans 400 × 200 : 40 pixels par cellule, centrée. */
    topology_build(&topo, &params);
    layout_init(&layout, &topo, (LayoutArea){100, 50, 400, 200});
    CHECK(near(layout.scale, 40), "échelle de la route : %f", (double)layout.scale);
    CHECK(near(layout.x[0], 120) && near(layout.y[0], 150), "route, cellule 0");
    CHECK(near(layout.x[4], 280) && near(layout.y[4], 150), "route, cellule 4");
    CHECK(near(layout.x[9], 480) && near(layout.angle[9], 0), "route, cellule 9");

    /* Anneau de 8 cellules : diamètre 8/π, plus une cellule de marge ; y vers le haut. */
    params.road_length = 8;
    params.ring = true;
    params.alpha = 0.0;
    topology_build(&topo, &params);
    layout_init(&layout, &topo, (LayoutArea){0, 0, 100, 100});
    double pi = 3.14159265358979323846;
    double scale = 100 / (8 / pi + 1);
    double r = 4 / pi * scale;
    CHECK(near(layout.scale, scale), "échelle de l'anneau : %f", (double)layout.scale);
    CHECK(near(layout.x[0], 50 + r) && near(layout.y[0], 50), "anneau, cellule 0 à droite");
    CHECK(near(layout.x[2], 50) && near(layout.y[2], 50 - r), "anneau, cellule 2 en haut");
    CHECK(near(layout.x[4], 50 - r) && near(layout.y[4], 50), "anneau, cellule 4 à gauche");
    CHECK(near(layout.angle[0], -90), "anneau, tangente : %f", (double)layout.angle[0]);

    LayoutColor stopped = layout_speed_color(0, 5);
    LayoutColor fast = layout_speed_color(5, 5);
    CHECK(stopped.r == 0x0e && stopped.g == 0x3d && stopped.b == 0x7e, "couleur de v = 0");
    CHECK(fast.r == 0x84 && fast.g == 0xb9 && fast.b == 0xf3, "couleur de v = v_max");
    for (int v = 1; v <= 9; v++) {
        LayoutColor a = layout_speed_color(v - 1, 9), b = layout_speed_color(v, 9);
        CHECK(b.r > a.r && b.g > a.g && b.b > a.b, "couleur non croissante à v = %d", v);
    }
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
    return check_report("test_visu (G3, G4)");
}
