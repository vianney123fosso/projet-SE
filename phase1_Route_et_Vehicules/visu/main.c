#define _POSIX_C_SOURCE 200809L /* mkdir avec -std=c11 */

#include "draw.h"
#include "raylib.h"
#include "rlgl.h"
#include "source.h"
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

/* visu fichier.obs : relecture d'un enregistrement (G3). Codes de retour : 0 à la fermeture de
   la fenêtre, 1 si le fichier est invalide ou la fenêtre impossible à ouvrir, 2 si le fichier
   est coupé avant toute donnée. */

/* Comme ../donnees pour les CSV : à lancer depuis le dossier de la phase. */
#define CAPTURE_DIR "../donnees/captures"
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

/* Enregistre l'image en cours de dessin. message reçoit le résultat, à afficher. */
static void capture(const char *title, int64_t t, char *message, size_t size) {
    if (mkdir(CAPTURE_DIR, 0777) != 0 && errno != EEXIST) {
        snprintf(message, size, "capture impossible : %s : %s", CAPTURE_DIR, strerror(errno));
        return;
    }
    char path[512];
    int length = (int)strcspn(title, ".");
    snprintf(path, sizeof path, "%s/%.*s_t%06" PRId64 ".png", CAPTURE_DIR, length, title, t);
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

static const char *end_notice(int cause) {
    switch (cause) {
    case OBS_END_NORMAL: return "fin de la simulation";
    case OBS_END_INTERRUPTED: return "fin : simulation interrompue (Ctrl-C)";
    case OBS_END_FAULT: return "fin : panne d'un véhicule";
    default: return "enregistrement interrompu : fin du fichier manquante";
    }
}

static int replay(const Source *source, const char *title) {
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1200, 700, TextFormat("%s — visu", title));
    if (!IsWindowReady()) {
        fprintf(stderr, "erreur : impossible d'ouvrir une fenêtre\n");
        return 1;
    }
    SetWindowMinSize(1000, 480);
    SetTargetFPS(60);
    draw_open();

    static Observation obs;
    Timeline timeline;
    timeline_init(&timeline, source->count);
    bool truncated = source->end_cause == OBS_END_NONE;
    char message[640] = "";
    double message_end = 0.0, work = 0.0;

    while (!WindowShouldClose()) {
        double start = GetTime();
        handle_keys(&timeline);
        timeline_advance(&timeline, GetFrameTime());
        if (source->count > 0) {
            source_get(source, timeline.current, &obs);
        }

        bool capturing = IsKeyPressed(KEY_F12);
        bool notice = truncated || timeline_at_end(&timeline);
        View view = {
            .topo = &source->topo,
            .obs = source->count > 0 ? &obs : NULL,
            .timeline = &timeline,
            .title = title,
            .notice = notice ? end_notice(source->end_cause) : NULL,
            .warning = truncated || source->end_cause == OBS_END_FAULT,
            /* Le message de la capture précédente ne doit pas figurer sur une capture. */
            .message = start < message_end && !capturing ? message : NULL,
            .frame_ms = 1000.0 * GetFrameTime(),
            .work_ms = 1000.0 * work,
        };
        BeginDrawing();
        draw_view(&view);
        if (capturing) {
            capture(title, source->count > 0 ? obs.t : 0, message, sizeof message);
            message_end = start + MESSAGE_SECONDS;
        }
        work = GetTime() - start;
        EndDrawing();
    }
    draw_close();
    CloseWindow();
    return 0;
}

int main(int argc, char **argv) {
    if (argc != 2 || argv[1][0] == '-') {
        fprintf(stderr, "usage : %s fichier.obs   (enregistré par ./sim ou ./sim_proc, option -r)\n",
                argv[0]);
        return 1;
    }
    Source source;
    int status = source_load(&source, argv[1]);
    if (status == SOURCE_INVALID) {
        fprintf(stderr, "erreur : %s : %s\n", argv[1], source.error);
    } else if (status == SOURCE_TRUNCATED) {
        fprintf(stderr, "%s : enregistrement interrompu\n", argv[1]);
    }
    if (source.has_topology && status != SOURCE_INVALID) {
        status = replay(&source, base_name(argv[1]));
    }
    source_free(&source);
    return status;
}
