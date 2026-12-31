#define _POSIX_C_SOURCE 200809L /* mkdtemp, popen avec -std=c11 */

#include "check.h"
#include "modele/giratoire.h"
#include "obs/feed.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

/* Format des observations (D35) : topologie, aller-retour, V5 lu par obs_dump, fichiers
   invalides et tronqués. obs_dump est pris dans le même dossier que ce test. */

static char bin_dir[1024];
static char tmp_dir[] = "/tmp/test_observ_XXXXXX";
static char output[65536];

/* Chemin d'un fichier du dossier temporaire (un seul à la fois). */
static const char *in_tmp(const char *name) {
    static char path[256];
    snprintf(path, sizeof path, "%s/%s", tmp_dir, name);
    return path;
}

/* Lance obs_dump sur un fichier ; sorties standard et d'erreur dans output. Renvoie le code. */
static int dump(const char *name) {
    char command[2048];
    snprintf(command, sizeof command, "'%s/obs_dump' '%s' 2>&1", bin_dir, in_tmp(name));
    FILE *pipe = popen(command, "r");
    if (pipe == NULL) {
        perror("popen");
        exit(1);
    }
    size_t size = fread(output, 1, sizeof output - 1, pipe);
    output[size] = '\0';
    int status = pclose(pipe);
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

static void write_bytes(const char *name, const void *data, size_t size) {
    FILE *file = fopen(in_tmp(name), "wb");
    if (file == NULL || fwrite(data, 1, size, file) != size || fclose(file) != 0) {
        perror(name);
        exit(1);
    }
}

static size_t read_bytes(const char *name, unsigned char *data, size_t capacity) {
    FILE *file = fopen(in_tmp(name), "rb");
    if (file == NULL) {
        perror(name);
        exit(1);
    }
    size_t size = fread(data, 1, capacity, file);
    fclose(file);
    return size;
}

static bool near(float a, double b) {
    return fabs((double)a - b) < 1e-5;
}

static void test_topology(void) {
    Params params;
    params_default(&params);
    params.road_length = 8;
    params.seed = 42;
    ObsTopology topo;
    topology_build(&topo, &params);
    CHECK(topo.cell_count == 8 && topo.ring == 0 && topo.seed == 42, "en-tête de la route");
    CHECK(near(topo.cells[3].x, 3) && near(topo.cells[3].y, 0), "cellule 3 de la route");
    CHECK(topo.cells[3].next == 4 && topo.cells[7].next == -1, "successeurs de la route");
    CHECK(topo.cells[8].x == 0 && topo.cells[8].next == 0, "cellule au-delà de L non nulle");

    params.ring = true;
    params.alpha = 0.0;
    topology_build(&topo, &params);
    double r = 8 / (2 * 3.14159265358979323846);
    CHECK(topo.ring == 1 && topo.cells[0].kind == CELL_RING, "en-tête de l'anneau");
    CHECK(near(topo.cells[0].x, r) && near(topo.cells[0].y, 0), "cellule 0 de l'anneau");
    CHECK(near(topo.cells[2].x, 0) && near(topo.cells[2].y, r), "cellule 2 : quart de tour");
    CHECK(topo.cells[7].next == 0, "anneau non refermé");
}

/* Enregistre V5 (L = 10, v_max = 3) par le même chemin que sim. Renvoie la taille du fichier. */
static size_t record_v5(const char *name, unsigned char *bytes, size_t capacity,
                        Observation *observations) {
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
    Options options = {.dir = tmp_dir, .record = in_tmp(name), .consumer = NULL};
    if (feed_open(&feed, &params, &options) != 0) {
        exit(1);
    }
    for (int t = 0; t <= 2; t++) {
        feed_publish(&feed, &state, 0);
        obs_build(&observations[t], &state, 0);
        if (t < 2) {
            sim_step(&state);
        }
    }
    CHECK(feed_close(&feed, OBS_END_NORMAL) == 0, "fermeture de l'enregistrement");
    state_free(&state);
    return read_bytes(name, bytes, capacity);
}

static void test_round_trip(const Observation *expected) {
    ObsReader reader;
    CHECK(obs_reader_open(&reader, in_tmp("v5.obs")) == OBS_READ_OBSERVATION, "ouverture");
    Params params;
    params_default(&params);
    params.road_length = 10;
    params.v_max = 3;
    ObsTopology topo;
    topology_build(&topo, &params);
    CHECK(memcmp(&reader.topo, &topo, sizeof topo) == 0, "topologie relue différente");

    Observation obs;
    for (int t = 0; t <= 2; t++) {
        CHECK(obs_reader_next(&reader, &obs) == OBS_READ_OBSERVATION, "lecture de t = %d", t);
        CHECK(memcmp(&obs, &expected[t], sizeof obs) == 0, "observation %d relue différente", t);
    }
    Observation end;
    obs_build_end(&end, OBS_END_NORMAL, 2);
    CHECK(obs_reader_next(&reader, &obs) == OBS_READ_END, "marqueur de fin");
    CHECK(memcmp(&obs, &end, sizeof obs) == 0, "marqueur relu différent");
    obs_reader_close(&reader);
}

static void test_v5(void) {
    CHECK(dump("v5.obs") == 0, "obs_dump sur V5");
    static const char *const expected[] = {
        "t=0 arrivees=0 entrees=0 sorties=0 perdues=0 passages=0 file=0 sur_route=3 processus=0 |"
        " 1:5:2 2:3:2 3:0:0\n",
        "t=1 arrivees=0 entrees=0 sorties=0 perdues=0 passages=0 file=0 sur_route=3 processus=0 |"
        " 1:8:3 2:4:1 3:1:1\n",
        "t=2 arrivees=0 entrees=0 sorties=1 perdues=0 passages=1 file=0 sur_route=2 processus=0 |"
        " 2:6:2 3:3:2\n",
        "fin t=2 cause=normale\n"};
    for (int k = 0; k < 4; k++) {
        CHECK(strstr(output, expected[k]) != NULL, "ligne absente : %s", expected[k]);
    }
}

static void test_settings(void) {
    Params params;
    params_default(&params);
    State state;
    state_init(&state, &params);
    static Observation obs;
    obs_build(&obs, &state, 0);
    CHECK(obs.alpha == params.alpha && obs.p == 0.0 && obs.queue_max == params.queue_max &&
              obs.switches == 0, "réglages dans l'observation");
    state_free(&state);
}

/* Attente et état dynamique (tâche 11), puis interblocage d'une voie d'anneau pleine. */
static void test_states(void) {
    Params params;
    params_default(&params);
    params.road_length = 3;
    params.alpha = 0.0;
    State state;
    state_init(&state, &params);
    for (int x = 0; x < 3; x++) {
        state_place(&state, x, 0);
    }
    state.vehicles[2].v = 2;
    grid_rebuild(&state);
    static Observation obs;
    obs_build(&obs, &state, 0);
    CHECK(obs_veh_state(&obs.vehicles[0]) == VEH_ST_SLOW &&
              obs_veh_state(&obs.vehicles[2]) == VEH_ST_FLUID, "fluide et lent");
    state.vehicles[0].v = 0;
    state.vehicles[0].wait_steps = FAMINE_WAIT_STEPS - 1;
    obs_build(&obs, &state, 0);
    CHECK(obs_veh_state(&obs.vehicles[0]) == VEH_ST_SLOW, "sous le seuil de famine");
    state.vehicles[0].wait_steps = FAMINE_WAIT_STEPS;
    obs_build(&obs, &state, 0);
    CHECK(obs_veh_state(&obs.vehicles[0]) == VEH_ST_FAMINE &&
              obs.vehicles[0].wait_steps == FAMINE_WAIT_STEPS, "famine");
    state_free(&state);

    /* Route : le véhicule de tête sort, ceux de derrière attendent puis repartent. */
    params.road_length = 10;
    state_init(&state, &params);
    state_place(&state, 0, 0);
    state_place(&state, 1, 0);
    grid_rebuild(&state);
    sim_step(&state);
    CHECK(state.vehicles[0].wait_steps == 1 && state.vehicles[1].wait_steps == 0, "compteur");
    sim_step(&state);
    CHECK(state.vehicles[0].wait_steps == 0, "remise à zéro");
    state_free(&state);

    params_default(&params);
    params.giratoire = true;
    params.lanes = 2;
    params.alpha = 0.0;
    state_init(&state, &params);
    for (int pos = 0; pos < GIR_RING; pos++) {
        int i = state_place(&state, gir_ring_cell(1, pos), 0);
        state.vehicles[i].dest = 0;
    }
    obs_build(&obs, &state, 0);
    int blocked = 0;
    for (int k = 0; k < obs.count; k++) {
        blocked += obs_veh_state(&obs.vehicles[k]) == VEH_ST_DEADLOCK;
    }
    CHECK(obs.inner_cycle == 1 && blocked == GIR_RING, "interblocage : %d", blocked);
    state_free(&state);
}

/* Écrit les size octets de bytes, attend ce code et ce message de obs_dump. */
static void expect(const char *what, const unsigned char *bytes, size_t size, int code,
                   const char *message) {
    write_bytes("essai.obs", bytes, size);
    int got = dump("essai.obs");
    CHECK(got == code, "%s : code %d, attendu %d", what, got, code);
    CHECK(strstr(output, message) != NULL, "%s : message « %s » absent", what, message);
}

static void test_bad_files(const unsigned char *good, size_t size) {
    static unsigned char bad[65536];
    const size_t topo = sizeof(ObsTopology);
    const size_t first = topo + OBS_HEADER_SIZE + 3 * sizeof(ObsVehicle);   /* début de t = 1 */

    memcpy(bad, good, size);
    bad[0] ^= 1;
    expect("nombre magique", bad, size, 1, "nombre magique inconnu");
    expect("texte court", (const unsigned char *)"bonjour", 7, 1, "nombre magique inconnu");

    memcpy(bad, good, size);
    bad[offsetof(ObsTopology, version)] = OBS_VERSION + 1;
    expect("version", bad, size, 1, "version inconnue");

    memcpy(bad, good, size);
    bad[first + offsetof(Observation, t)] = 5;
    expect("t non consécutif", bad, size, 1, "t ne croît pas de 1");

    memcpy(bad, good, size);
    bad[topo + offsetof(Observation, count)] = 11;
    expect("trop de véhicules", bad, size, 1, "nombre de véhicules hors limites");

    memcpy(bad, good, size);
    bad[topo + OBS_HEADER_SIZE + offsetof(ObsVehicle, cell)] = 10;
    expect("cellule inconnue", bad, size, 1, "véhicule hors de la topologie");

    memcpy(bad, good, size);
    bad[size] = 0;
    expect("données après le marqueur", bad, size + 1, 1, "données après le marqueur");

    expect("coupé dans la topologie", good, 100, 2, "enregistrement interrompu");
    expect("coupé dans une observation", good, first - 8, 2, "enregistrement interrompu");
    expect("coupé dans un en-tête", good, first + 20, 2, "enregistrement interrompu");
    expect("sans marqueur", good, size - OBS_HEADER_SIZE, 2, "enregistrement interrompu");
    /* Le contenu lu avant la coupure est affiché. */
    CHECK(strstr(output, "t=2 ") != NULL, "contenu lu avant la coupure absent");
    CHECK(dump("absent.obs") == 1, "fichier absent accepté");
}

int main(int argc, char **argv) {
    (void)argc;
    const char *slash = strrchr(argv[0], '/');
    int length = slash != NULL ? (int)(slash - argv[0]) : 1;
    snprintf(bin_dir, sizeof bin_dir, "%.*s", length, slash != NULL ? argv[0] : ".");
    if (mkdtemp(tmp_dir) == NULL) {
        perror("mkdtemp");
        return 1;
    }

    static unsigned char bytes[65536];
    static Observation observations[3];
    test_topology();
    size_t size = record_v5("v5.obs", bytes, sizeof bytes, observations);
    CHECK(size == sizeof(ObsTopology) + 4 * OBS_HEADER_SIZE + 8 * sizeof(ObsVehicle),
          "taille du fichier V5 : %zu", size);
    test_round_trip(observations);
    test_v5();
    test_settings();
    test_states();
    test_bad_files(bytes, size);

    unlink(in_tmp("v5.obs"));
    unlink(in_tmp("essai.obs"));
    rmdir(tmp_dir);
    return check_report("test_observ (D35)");
}
