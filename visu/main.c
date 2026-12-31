/* Rôle : fenêtre, clavier, souris et captures.
 * Décisions : D33, D35, D41.
 * Invariants : n'agit pas sur le modèle.
 * Fonctions clés : main.
 */
#define _POSIX_C_SOURCE 200809L /* mkdir avec -std=c11 */

#include "render/draw.h"
#include "raylib.h"
#include "rlgl.h"
#include "source.h"
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

/* Deux usages :
   - visu fichier.obs : relecture d'un enregistrement (G3) ;
   - visu --fd N --dossier D [--cmd-fd M] : consommateur de la ressource observable, lancé
     par -g (G4) ; M : canal de commande vers le parent (tâche 9).
   Codes de retour : 0 à la fermeture de la fenêtre, 1 si le fichier ou le segment est invalide
   ou la fenêtre impossible à ouvrir, 2 si le fichier est coupé avant toute donnée. */

#define MESSAGE_SECONDS 4.0

#ifdef __SANITIZE_ADDRESS__
/* 408 octets laissés par GLFW et libX11 à l'ouverture du clavier : une fenêtre raylib vide donne
   le même rapport. Les autres fuites restent signalées. */
const char *__lsan_default_suppressions(void);
const char *__lsan_default_suppressions(void) {
    return "leak:_XimOpenIM\n";
}
#endif

static const char *base_name(const char *path) {
    const char *slash = strrchr(path, '/');
    return slash != NULL ? slash + 1 : path;
}

/* Enregistre l'image en cours de dessin dans dir, créé au besoin : <dossier du .obs>/captures en
   relecture, D/captures en direct. message reçoit le résultat, à afficher. */
static void capture(const char *dir, const char *name, int64_t t, char *message, size_t size) {
    if (mkdir(dir, 0777) != 0 && errno != EEXIST) {
        snprintf(message, size, "capture impossible : %s : %s", dir, strerror(errno));
        return;
    }
    char path[4400];
    snprintf(path, sizeof path, "%s/%s_t%06" PRId64 ".png", dir, name, t);
    rlDrawRenderBatchActive();   /* envoie à la carte ce qui reste à dessiner */
    Image image = LoadImageFromScreen();
    bool saved = ExportImage(image, path);
    UnloadImage(image);
    snprintf(message, size, "%s %s", saved ? "capture enregistrée :" : "capture impossible :", path);
}

static bool pressed(int key) {
    return IsKeyPressed(key) || IsKeyPressedRepeat(key);
}

static void handle_keys(Timeline *timeline) {
    if (IsKeyPressed(KEY_SPACE)) {
        timeline_toggle(timeline);
    }
    if (pressed(KEY_RIGHT)) {
        timeline_step(timeline, 1);
    }
    if (pressed(KEY_LEFT)) {
        timeline_step(timeline, -1);
    }
    if (IsKeyPressed(KEY_HOME)) {
        timeline_first(timeline);
    }
    if (IsKeyPressed(KEY_END)) {
        timeline_last(timeline);
    }
    /* + et − par le caractère tapé : leur touche dépend du clavier (AZERTY, QWERTY). */
    for (int c = GetCharPressed(); c != 0; c = GetCharPressed()) {
        if (c == '+' || c == '=') {
            timeline_change_speed(timeline, 1);
        } else if (c == '-') {
            timeline_change_speed(timeline, -1);
        }
    }
}

static const char *end_notice(const Source *source) {
    switch (source->end_cause) {
    case OBS_END_NORMAL: return "fin de la simulation";
    case OBS_END_INTERRUPTED: return "fin : simulation interrompue";
    case OBS_END_FAULT: return "fin : panne d'un véhicule";
    default:
        return source->live ? "simulation interrompue (parent disparu)"
                            : "enregistrement interrompu : fin du fichier manquante";
    }
}

static const char *state_name(SimState state) {
    switch (state) {
    case SIM_RUNNING: return "en cours";
    case SIM_WAITING: return "en cours, attend une place";
    case SIM_FINISHED: return "terminée";
    case SIM_INTERRUPTED: return "interrompue";
    case SIM_FAULT: return "panne d'un véhicule";
    case SIM_ORPHAN: return "parent disparu";
    }
    return "";
}

/* Direct : lit dans le tampon ce que demande la chronologie, et rien de plus. En pause, rien
   n'est lu : le tampon se remplit et la simulation attend (D37). */
static void consume(Source *source, Timeline *timeline) {
    for (long wanted = timeline_take_wanted(timeline); wanted > 0 && source_pull(source); wanted--) {
        timeline_extend(timeline, source->first, source->count);
    }
    if (source->ended && timeline->open) {
        timeline_close(timeline);
    }
}

/* Boucle de la fenêtre, en relecture ou en direct. Renvoie 0 à la fermeture, 1 sans fenêtre. */
static int show(Source *source, const char *title, const char *capture_dir, const char *capture_name) {
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1200, 700, TextFormat("%s — visu", title));
    if (!IsWindowReady()) {
        fprintf(stderr, "erreur : impossible d'ouvrir une fenêtre\n");
        return 1;
    }
    SetWindowMinSize(1100, 720);
    SetTargetFPS(60);
    if (source->topo.branches > 0) {
        /* Quatre branches et tableau de bord, sans dépasser l'écran : sinon le panneau de
           droite sort de la zone visible. */
        int screen = GetCurrentMonitor();
        int width = GetMonitorWidth(screen) - 20, height = GetMonitorHeight(screen) - 80;
        SetWindowSize(width < 1440 ? width : 1440, height < 900 ? height : 900);
    }
    draw_open();

    static Observation obs;
    Timeline timeline;
    if (source->live) {
        timeline_init_live(&timeline);
    } else {
        timeline_init(&timeline, source->count);
    }
    bool dashboard = true, graphs = false;
    Controls controls = {0};
    static Observation latest;
    char message[640] = "";
    double message_end = 0.0, work = 0.0;
    int64_t shown_t = -1;   /* t de l'image précédente */

    while (!WindowShouldClose()) {
        double start = GetTime();
        handle_keys(&timeline);
        if (IsKeyPressed(KEY_D)) {
            dashboard = !dashboard;
        }
        if (IsKeyPressed(KEY_H)) {
            graphs = !graphs;
        }
        timeline_advance(&timeline, GetFrameTime());
        Panel panel = {0};
        if (source->live) {
            if (dashboard && draw_stop_clicked()) {
                source_stop(source);
            }
            consume(source, &timeline);
            SimState state = source_state(source);
            panel = (Panel){
                .pid = source->tap.shared->parent_pid,
                .state = state_name(state),
                .alert = state == SIM_FAULT || state == SIM_ORPHAN,
                .lead = source_lead(source),
                .slots = OBS_SLOTS,
                .can_stop = source_can_stop(source),
                .stop_sent = source->stop_sent,
            };
        }
        if (source->count > 0) {
            source_get(source, timeline.current, &obs);
            if (obs.t != shown_t) {
                shown_t = obs.t;
                message_end = 0.0;   /* le message de capture concernait l'ancien t (B20) */
            }
            /* Les réglages se lisent sur la plus récente, pas sur celle qu'on revoit. */
            source_get(source, source->count - 1, &latest);
        }

        bool capturing = IsKeyPressed(KEY_F12);
        /* Fichier coupé : signalé tout le temps. Sinon, la fin est annoncée à sa place. */
        bool truncated = !source->live && source->end_cause == OBS_END_NONE;
        bool notice = truncated || timeline_at_end(&timeline);
        View view = {
            .topo = &source->topo,
            .obs = source->count > 0 ? &obs : NULL,
            .latest = source->count > 0 ? &latest : NULL,
            .source = source,
            .controls = &controls,
            .dashboard = dashboard,
            .graphs = graphs,
            .timeline = &timeline,
            .panel = source->live ? &panel : NULL,
            .title = title,
            .notice = notice ? end_notice(source) : NULL,
            .warning = source->end_cause == OBS_END_NONE || source->end_cause == OBS_END_FAULT,
            /* Le message de la capture précédente ne doit pas figurer sur une capture. */
            .message = start < message_end && !capturing ? message : NULL,
            .frame_ms = 1000.0 * GetFrameTime(),
            .work_ms = 1000.0 * work,
        };
        BeginDrawing();
        Action action = draw_view(&view);
        if (action.type == ACTION_DASHBOARD) {
            dashboard = !dashboard;
        } else if (action.type == ACTION_GRAPHS) {
            graphs = !graphs;
        } else if (action.type != 0 && source->count > 0) {
            controls_change(&controls, source, &latest, action.type, action.direction);
        }
        if (capturing) {
            capture(capture_dir, capture_name, source->count > 0 ? obs.t : 0, message, sizeof message);
            message_end = start + MESSAGE_SECONDS;
        }
        work = GetTime() - start;
        EndDrawing();
    }
    draw_close();
    CloseWindow();
    return 0;
}

static int replay(const char *path) {
    Source source;
    int status = source_load(&source, path);
    if (status == SOURCE_INVALID) {
        fprintf(stderr, "erreur : %s : %s\n", path, source.error);
    } else if (status == SOURCE_TRUNCATED) {
        fprintf(stderr, "%s : enregistrement interrompu\n", path);
    }
    if (source.has_topology && status != SOURCE_INVALID) {
        const char *title = base_name(path);
        char name[256];
        snprintf(name, sizeof name, "%.*s", (int)strcspn(title, "."), title);
        /* Chemin du fichier jusqu'au dernier « / » compris ; rien pour le dossier courant. */
        char captures[4096];
        int length = snprintf(captures, sizeof captures, "%.*scaptures", (int)(title - path), path);
        if (length < 0 || (size_t)length >= sizeof captures) {
            fprintf(stderr, "erreur : chemin trop long : %s\n", path);
            status = 1;
        } else {
            status = show(&source, title, captures, name);
        }
    }
    source_free(&source);
    return status;
}

static int follow(int fd, const char *dir, int cmd_fd) {
    Source source;
    if (source_attach(&source, fd) != 0) {
        return 1;
    }
    source.cmd_fd = cmd_fd;
    char captures[4096];
    int length = snprintf(captures, sizeof captures, "%s/captures", dir);
    if (length < 0 || (size_t)length >= sizeof captures) {
        fprintf(stderr, "erreur : chemin trop long : %s\n", dir);
        source_free(&source);
        return 1;
    }
    int status = show(&source, "en direct", captures, "direct");
    source_free(&source);
    return status;
}

/* Descripteur donné par le parent, ou -1. */
static int parse_fd(const char *text) {
    char *end;
    errno = 0;
    long fd = strtol(text, &end, 10);
    return errno == 0 && end != text && *end == '\0' && fd >= 0 && fd <= INT_MAX ? (int)fd : -1;
}

int main(int argc, char **argv) {
    if (argc == 2 && argv[1][0] != '-') {
        return replay(argv[1]);
    }
    bool live = (argc == 5 || argc == 7) && strcmp(argv[1], "--fd") == 0 &&
                strcmp(argv[3], "--dossier") == 0 &&
                (argc == 5 || strcmp(argv[5], "--cmd-fd") == 0);
    if (live && parse_fd(argv[2]) >= 0) {
        return follow(parse_fd(argv[2]), argv[4], argc == 7 ? parse_fd(argv[6]) : -1);
    }
    fprintf(stderr,
            "usage : %s fichier.obs            (enregistré par ./sim ou ./sim_proc, option -r)\n"
            "        %s --fd N --dossier D [--cmd-fd M]   (lancé par ./sim ou ./sim_proc, -g)\n",
            argv[0], argv[0]);
    return 1;
}
