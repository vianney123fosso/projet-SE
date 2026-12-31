/* Rôle : lecteur de .obs et consommateur de test.
 * Décisions : D35, D36.
 * Invariants : n'agit pas sur la simulation.
 * Fonctions clés : dump_file, follow.
 */
#define _POSIX_C_SOURCE 200809L /* nanosleep avec -std=c11 */

#include "obs/cmdbus.h"
#include "obs/obsbus.h"
#include <errno.h>
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Deux usages (D35) :
   - obs_dump fichier.obs : affiche un fichier en texte ;
   - obs_dump --fd N --dossier D : consommateur de la ressource observable (lancé par -g),
     recopie ce qu'il lit dans D/direct.obs.
   Codes de retour : 0 flux complet, 1 format invalide, 2 enregistrement interrompu (fin avant
   le marqueur). */

/* Options de test du mode direct ; −1 : inactive. */
typedef struct {
    bool slow;           /* --lent : 50 ms après chaque observation */
    long pause_after;    /* --pause-apres N : cesse de consommer, surveille le parent */
    long quit_after;     /* --quitter-apres N : se termine, code 0 */
    long stop_after;     /* --arret-apres N : envoie CMD_STOP sur --cmd-fd */
    long reset_after;    /* --reinit-apres N : envoie CMD_RESET sur --cmd-fd */
    long cmd_fd;
} TestOptions;

static const char *cause_name(int cause) {
    switch (cause) {
    case OBS_END_NORMAL: return "normale";
    case OBS_END_INTERRUPTED: return "interruption";
    case OBS_END_FAULT: return "panne";
    default: return "inconnue";
    }
}

/* --reglages : ajoute les réglages en vigueur à chaque ligne. */
static bool show_settings = false;
/* --etats : ajoute à chaque véhicule « :wN:ETAT » (pas à l'arrêt, état dynamique). */
static bool show_states = false;

/* model_only : champs du modèle seulement, identiques pour sim et sim_proc (D28). */
static void print_observation(const Observation *obs, bool model_only, int lanes,
                              int branches) {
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
        if (lanes > 1) {
            printf(":%" PRId32 "%s%s", car->lane, car->flags & OBS_VEH_AMBULANCE ? "A" : "",
                   car->flags & OBS_VEH_YIELDING ? "C" : "");
        }
        if (branches > 0) {
            printf(">%" PRId32, car->dest);
        }
        if (show_states) {
            static const char *const states[] = {"FLUID", "SLOW", "FAMINE", "DEADLOCK"};
            printf(":w%" PRId32 ":%s", car->wait_steps, states[obs_veh_state(car)]);
        }
    }
    if (branches > 0 && (obs->beta > 0.0 || obs->ped_crossed > 0)) {
        printf(" ; pietons traverses=%" PRId64 " perdus=%" PRId64 " int=%d ext=%d", obs->ped_crossed,
               obs->ped_lost, (int)obs->ring_int, (int)obs->ring_ext);
        for (int f = 0; f < PED_FLOWS; f++) {
            printf(" %d:%d:%d", (int)obs->ped_queue[f], (int)obs->ped_wave[f],
                   (int)obs->ped_half[f]);
        }
    }
    if (show_settings) {
        printf(" ; alpha=%g p=%g gamma=%g q_max=%d interrupteurs=%d", obs->alpha, obs->p,
               obs->gamma, (int)obs->queue_max, (int)obs->switches);
    }
    printf("\n");
}

static int dump_file(const char *path, bool model_only) {
    ObsReader reader;
    int result = obs_reader_open(&reader, path);
    if (result == OBS_READ_OBSERVATION) {
        const ObsTopology *topo = &reader.topo;
        printf("version=%" PRIu32 " cellules=%" PRId32 " v_max=%" PRId32 " anneau=%" PRId32
               " graine=%" PRIu64 " ; véhicules : id:cellule:vitesse%s\n",
               topo->version, topo->cell_count, topo->v_max, topo->ring, topo->seed,
               topo->lanes > 1 ? ":voie (A ambulance, C rangé)" : "");
    }

    Observation obs;
    while (result == OBS_READ_OBSERVATION) {
        result = obs_reader_next(&reader, &obs);
        if (result == OBS_READ_OBSERVATION) {
            print_observation(&obs, model_only, reader.topo.lanes, reader.topo.branches);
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

static void sleep_ms(long ms) {
    struct timespec delay = {ms / 1000, (ms % 1000) * 1000000L};
    while (nanosleep(&delay, &delay) != 0 && errno == EINTR) {
    }
}

static int follow(int fd, const char *dir, const TestOptions *options) {
    ObsTap tap;
    if (tap_attach(&tap, fd) != 0) {
        return 1;
    }
    char path[4096];
    int length = snprintf(path, sizeof path, "%s/direct.obs", dir);
    if (length < 0 || (size_t)length >= sizeof path) {
        fprintf(stderr, "erreur : chemin trop long : %s\n", dir);
        return 1;
    }
    ObsWriter writer;
    if (obs_writer_open(&writer, path, &tap.shared->topo) != 0) {
        return 1;
    }

    int code = -1;
    int cause = OBS_END_NONE;
    while (code < 0) {
        if (tap.read == options->quit_after) {
            code = 0;
            break;
        }
        Observation obs;
        int event;
        if (tap.read == options->pause_after) {
            sleep_ms(100);
            event = tap_parent_alive(&tap) ? TAP_NOTHING : TAP_ORPHAN;
        } else {
            event = tap_next(&tap, &obs, 100);
        }
        switch (event) {
        case TAP_OBSERVATION:
            obs_writer_put(&writer, &obs);
            if (tap.read == options->stop_after && !cmd_send((int)options->cmd_fd, CMD_STOP, 0)) {
                fprintf(stderr, "commande d'arrêt non envoyée\n");
            }
            if (tap.read == options->reset_after &&
                !cmd_send((int)options->cmd_fd, CMD_RESET, 0)) {
                fprintf(stderr, "commande de réinitialisation non envoyée\n");
            }
            if (options->slow) {
                sleep_ms(50);
            }
            break;
        case TAP_END:
            cause = obs.end_cause;
            code = 0;
            break;
        case TAP_ORPHAN:
            fprintf(stderr, "parent disparu : enregistrement interrompu\n");
            code = 2;
            break;
        default:
            break;
        }
    }
    if (obs_writer_close(&writer, cause) != 0) {
        code = 1;
    }
    tap_detach(&tap);
    return code;
}

static int usage(const char *program) {
    fprintf(stderr,
            "usage : %s [--modele] [--reglages] [--etats] fichier.obs\n"
            "        %s --fd N --dossier D   (lancé par sim ou sim_proc, option -g)\n"
            "        options de test : --lent, --pause-apres N, --quitter-apres N, --arret-apres N,\n                          --reinit-apres N\n",
            program, program);
    return 1;
}

/* Entier positif ou nul, ou −1. */
static long parse_count(const char *text) {
    char *end;
    errno = 0;
    long value = strtol(text, &end, 10);
    return errno == 0 && end != text && *end == '\0' && value >= 0 && value <= INT32_MAX ? value : -1;
}

int main(int argc, char **argv) {
    bool model_only = false;
    const char *path = NULL;
    const char *dir = NULL;
    long fd = -1;
    TestOptions options = {.slow = false, .pause_after = -1, .quit_after = -1,
                           .stop_after = -1, .reset_after = -1, .cmd_fd = -1};

    for (int i = 1; i < argc; i++) {
        long *count = NULL;
        if (strcmp(argv[i], "--modele") == 0) {
            model_only = true;
        } else if (strcmp(argv[i], "--reglages") == 0) {
            show_settings = true;
        } else if (strcmp(argv[i], "--etats") == 0) {
            show_states = true;
        } else if (strcmp(argv[i], "--lent") == 0) {
            options.slow = true;
        } else if (strcmp(argv[i], "--fd") == 0) {
            count = &fd;
        } else if (strcmp(argv[i], "--pause-apres") == 0) {
            count = &options.pause_after;
        } else if (strcmp(argv[i], "--cmd-fd") == 0) {
            count = &options.cmd_fd;
        } else if (strcmp(argv[i], "--arret-apres") == 0) {
            count = &options.stop_after;
        } else if (strcmp(argv[i], "--reinit-apres") == 0) {
            count = &options.reset_after;
        } else if (strcmp(argv[i], "--quitter-apres") == 0) {
            count = &options.quit_after;
        } else if (strcmp(argv[i], "--dossier") == 0 && i + 1 < argc) {
            dir = argv[++i];
        } else if (argv[i][0] != '-' && path == NULL) {
            path = argv[i];
        } else {
            return usage(argv[0]);
        }
        if (count != NULL) {
            if (i + 1 >= argc || (*count = parse_count(argv[++i])) < 0) {
                return usage(argv[0]);
            }
        }
    }
    if (fd >= 0 && dir != NULL && path == NULL) {
        return follow((int)fd, dir, &options);
    }
    if (path != NULL && fd < 0 && dir == NULL) {
        return dump_file(path, model_only);
    }
    return usage(argv[0]);
}
