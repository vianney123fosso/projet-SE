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

static Action handle_keys(Timeline *timeline, bool *still) {
    Action action = {ACTION_NONE, 0, 0};
    if (IsKeyPressed(KEY_SPACE)) {
        action.type = ACTION_PLAY;
    }
    if (pressed(KEY_RIGHT)) {
        action.type = ACTION_NEXT;
    }
    if (pressed(KEY_LEFT)) {
        action.type = ACTION_PREVIOUS;
    }
    if (IsKeyPressed(KEY_HOME)) {
        timeline_first(timeline);
    }
    if (IsKeyPressed(KEY_END)) {
        timeline_last(timeline);
    }
    /* Lettres et + − par le caractère tapé : leur touche dépend du clavier (AZERTY, QWERTY). */
    for (int c = GetCharPressed(); c != 0; c = GetCharPressed()) {
        switch (c) {
        case '+':
        case '=': action.type = ACTION_FASTER; break;
        case '-': action.type = ACTION_SLOWER; break;
        case 'd':
        case 'D': action.type = ACTION_DASHBOARD; break;
        case 'h':
        case 'H': action.type = ACTION_GRAPHS; break;
        case 'x':
        case 'X': action.type = ACTION_SE; break;
        case 'm':
        case 'M': *still = !*still; break;   /* mouvement réduit */
        default: break;
        }
    }
    return action;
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

/* Ce qui reste d'une image à l'autre. */
typedef struct {
    Timeline timeline;
    Controls controls;
    bool dashboard, graphs, se_layer, still;   /* still : sans interpolation (touche M) */
    bool resetting;      /* CMD_RESET envoyé : lire jusqu'à la nouvelle observation t = 0 */
    bool closing;        /* « Arrêter » : fermer quand la simulation a fini */
    const char *headline;
    double headline_end;
} Ui;

/* Lit une observation et la donne à la chronologie. */
static bool pull(Source *source, Ui *ui) {
    long restarts = source->restarts;
    if (!source_pull(source)) {
        return false;
    }
    if (source->restarts != restarts) {
        timeline_restart(&ui->timeline);
        ui->resetting = false;
    }
    timeline_extend(&ui->timeline, source->first, source->count);
    return true;
}

/* Direct : lit dans le tampon ce que demande la chronologie, et rien de plus. En pause, rien
   n'est lu : le tampon se remplit et la simulation attend (D37). Après « Réinitialiser » ou
   « Arrêter », tout est lu, même en pause : le parent doit pouvoir avancer jusqu'à la commande. */
static void consume(Source *source, Ui *ui) {
    long wanted = timeline_take_wanted(&ui->timeline);
    if (ui->resetting || ui->closing) {
        while ((ui->resetting || ui->closing) && pull(source, ui)) {
        }
    } else {
        for (; wanted > 0 && pull(source, ui); wanted--) {
        }
    }
    if (source->ended && ui->timeline.open) {
        timeline_close(&ui->timeline);
    }
}

static void say(Ui *ui, const char *text) {
    ui->headline = text;
    ui->headline_end = GetTime() + MESSAGE_SECONDS;
}

static void apply(Ui *ui, Source *source, const Observation *latest, Action action) {
    bool live = source->live && !source->ended && source->cmd_fd >= 0;
    switch (action.type) {
    case ACTION_DASHBOARD: ui->dashboard = !ui->dashboard; break;
    case ACTION_GRAPHS: ui->graphs = !ui->graphs; break;
    case ACTION_SE: ui->se_layer = !ui->se_layer; break;
    case ACTION_PLAY: timeline_toggle(&ui->timeline); break;
    case ACTION_PREVIOUS: timeline_step(&ui->timeline, -1); break;
    case ACTION_NEXT: timeline_step(&ui->timeline, 1); break;
    case ACTION_SLOWER: timeline_change_speed(&ui->timeline, -1); break;
    case ACTION_FASTER: timeline_change_speed(&ui->timeline, 1); break;
    case ACTION_SCENARIO: {
        /* La topologie ne change pas en cours d'exécution : l'autre scénario se relance. */
        bool gir = source->topo.branches > 0;
        if (action.arg == 3 && (gir || source->topo.ring || source->topo.lanes != 2)) {
            say(ui, "Route 2 voies : lancer make demo-route2-amb");
        } else if (action.arg < 3 && !gir) {
            say(ui, "Giratoire : lancer make demo-soutenance");
        } else if (action.arg < 3 && live && latest != NULL) {
            preset_apply(&ui->controls, source, action.arg);
            ui->resetting = true;
        }
        break;
    }
    case ACTION_SET:
        if (live) {
            controls_set(&ui->controls, source, action.arg, action.value);
        }
        break;
    case ACTION_RESET:
        if (live && source_send(source, CMD_RESET, 0)) {
            ui->resetting = true;
        }
        break;
    case ACTION_STOP:
        if (source->live) {
            source_stop(source);
            ui->closing = true;
        }
        break;
    default: break;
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
    SetWindowMinSize(683, 534);
    SetTargetFPS(60);
    /* Taille de la maquette, sans dépasser l'écran : le dessin se met à l'échelle. */
    int screen = GetCurrentMonitor();
    int width = GetMonitorWidth(screen) - 20, height = GetMonitorHeight(screen) - 80;
    SetWindowSize(width < 1366 ? width : 1366, height < 1067 ? height : 1067);
    draw_open();

    static Observation obs, previous, latest;
    static Ui ui;
    ui = (Ui){.dashboard = true, .graphs = true};
    if (source->live) {
        timeline_init_live(&ui.timeline);
    } else {
        timeline_init(&ui.timeline, source->count);
    }
    char message[640] = "";
    double message_end = 0.0;
    int64_t shown_t = -1;    /* t de l'image précédente */
    double step_start = 0.0; /* instant où ce pas est apparu */
    bool moving = false;     /* ce pas s'est substitué au précédent pendant la lecture */

    while (!WindowShouldClose()) {
        double now = GetTime();
        Action key = handle_keys(&ui.timeline, &ui.still);
        if (source->count > 0) {
            source_get(source, source->count - 1, &latest);
        }
        apply(&ui, source, source->count > 0 ? &latest : NULL, key);
        timeline_advance(&ui.timeline, GetFrameTime());
        if (source->live) {
            consume(source, &ui);
            if (ui.closing && source->ended) {
                break;
            }
        }
        bool has = source->count > 0;
        const Observation *before = NULL;
        long index = ui.timeline.current;
        if (has) {
            source_get(source, index, &obs);
            if (obs.t != shown_t) {
                moving = ui.timeline.playing && obs.t == shown_t + 1;
                step_start = now;
                shown_t = obs.t;
                message_end = 0.0;   /* le message de capture concernait l'ancien t (B20) */
            }
            if (source_window_start(source, index, 1) < index) {
                source_get(source, index - 1, &previous);
                before = &previous;
            }
            /* Les réglages se lisent sur la plus récente, pas sur celle qu'on revoit. */
            source_get(source, source->count - 1, &latest);
        }
        /* En pause ou au pas à pas : exactement sur le pas t. */
        double u = 1.0;
        if (moving && ui.timeline.playing && !ui.still) {
            u = (now - step_start) * timeline_speed(&ui.timeline);
        }

        bool capturing = IsKeyPressed(KEY_F12);
        /* Fichier coupé : signalé tout le temps. Sinon, la fin est annoncée à sa place. */
        bool truncated = !source->live && source->end_cause == OBS_END_NONE;
        bool notice = truncated || timeline_at_end(&ui.timeline) || (source->live && source->ended);
        View view = {
            .source = source,
            .obs = has ? &obs : NULL,
            .prev = before,
            .latest = has ? &latest : NULL,
            .index = index,
            .u = (float)(u > 1.0 ? 1.0 : u),
            .time = now,
            .controls = &ui.controls,
            .timeline = &ui.timeline,
            .live = source->live && !source->ended && source->cmd_fd >= 0,
            .dashboard = ui.dashboard,
            .graphs = ui.graphs,
            .se_layer = ui.se_layer,
            .headline = now < ui.headline_end ? ui.headline : NULL,
            .notice = notice ? end_notice(source) : NULL,
            .warning = source->end_cause == OBS_END_NONE || source->end_cause == OBS_END_FAULT,
            /* Le message de la capture précédente ne doit pas figurer sur une capture. */
            .message = now < message_end && !capturing ? message : NULL,
        };
        BeginDrawing();
        Action click = draw_view(&view);
        apply(&ui, source, has ? &latest : NULL, click);
        if (capturing) {
            capture(capture_dir, capture_name, has ? obs.t : 0, message, sizeof message);
            message_end = now + MESSAGE_SECONDS;
        }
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
