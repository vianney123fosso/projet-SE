#include "observ.h"
#include <inttypes.h>
#include <string.h>

/* Affiche un fichier .obs en texte. Codes de retour (D35) : 0 fichier complet, 1 format
   invalide, 2 enregistrement interrompu (fin de fichier avant le marqueur). */

static const char *cause_name(int cause) {
    switch (cause) {
    case OBS_END_NORMAL: return "normale";
    case OBS_END_INTERRUPTED: return "interruption";
    case OBS_END_FAULT: return "panne";
    default: return "inconnue";
    }
}

/* model_only : champs du modèle seulement, identiques pour sim et sim_proc (D28). */
static void print_observation(const Observation *obs, bool model_only) {
    printf("t=%" PRId64 " arrivees=%" PRId64 " entrees=%" PRId64 " sorties=%" PRId64
           " perdues=%" PRId64 " passages=%" PRId64 " file=%" PRId32 " sur_route=%" PRId32,
           obs->t, obs->arrivals, obs->entries, obs->exits, obs->lost, obs->passages, obs->queue,
           obs->active);
    if (!model_only) {
        printf(" processus=%" PRId32, obs->processes);
    }
    printf(" |");
    for (int k = 0; k < obs->count; k++) {
        const ObsVehicle *car = &obs->vehicles[k];
        printf(" %" PRId64 ":%" PRId32 ":%" PRId32, car->id, car->cell, car->v);
    }
    printf("\n");
}

static int dump_file(const char *path, bool model_only) {
    ObsReader reader;
    int result = obs_reader_open(&reader, path);
    if (result == OBS_READ_OBSERVATION) {
        const ObsTopology *topo = &reader.topo;
        printf("version=%" PRIu32 " cellules=%" PRId32 " v_max=%" PRId32 " anneau=%" PRId32
               " graine=%" PRIu64 " ; véhicules : id:cellule:vitesse\n",
               topo->version, topo->cell_count, topo->v_max, topo->ring, topo->seed);
    }

    Observation obs;
    while (result == OBS_READ_OBSERVATION) {
        result = obs_reader_next(&reader, &obs);
        if (result == OBS_READ_OBSERVATION) {
            print_observation(&obs, model_only);
        }
    }
    if (result == OBS_READ_END) {
        printf("fin t=%" PRId64 " cause=%s\n", obs.t, cause_name(obs.end_cause));
    }
    obs_reader_close(&reader);

    if (fflush(stdout) != 0) {
        perror("sortie");
        return 1;
    }
    if (result == OBS_READ_INVALID) {
        fprintf(stderr, "erreur : %s : %s\n", path, reader.error);
        return 1;
    }
    if (result == OBS_READ_TRUNCATED) {
        fprintf(stderr, "%s : enregistrement interrompu\n", path);
        return 2;
    }
    return 0;
}

int main(int argc, char **argv) {
    bool model_only = false;
    const char *path = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--modele") == 0) {
            model_only = true;
        } else if (argv[i][0] != '-' && path == NULL) {
            path = argv[i];
        } else {
            path = NULL;
            break;
        }
    }
    if (path == NULL) {
        fprintf(stderr, "usage : %s [--modele] fichier.obs\n", argv[0]);
        return 1;
    }
    return dump_file(path, model_only);
}
