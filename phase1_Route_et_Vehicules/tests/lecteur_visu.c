#define _POSIX_C_SOURCE 200809L /* nanosleep avec -std=c11 */

#include "source.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* G4 : lit la ressource observable par source.c, comme visu mais sans fenêtre (lancé par -g,
   tests/source_directe.sh). Recopie dans D/direct.obs, comme obs_dump, et contrôle l'historique
   à chaque lecture. Codes : 0 flux complet, 1 contrôle échoué, 2 parent disparu.

   VISU_PAUSE=N : après N observations, ne lit plus jusqu'à la fin de la simulation ou la mort du
   parent, puis reprend, comme une pause suivie d'une lecture.
   VISU_ARRET=N : après N observations, demande l'arrêt, puis encore une fois après la fin. */

static void fail(const char *what) {
    fprintf(stderr, "lecteur_visu : ÉCHEC : %s\n", what);
    exit(1);
}

static void sleep_1ms(void) {
    nanosleep(&(struct timespec){0, 1000000L}, NULL);
}

static long number(const char *name) {
    const char *value = getenv(name);
    return value != NULL ? atol(value) : -1;
}

static void check_history(const Source *source) {
    static Observation obs;
    long kept = source->count - source->first;
    if (kept != (source->count < SOURCE_HISTORY ? source->count : SOURCE_HISTORY)) {
        fail("nombre d'observations gardées");
    }
    long probes[] = {source->first, source->first + kept / 2, source->count - 1};
    for (int k = 0; k < 3; k++) {
        source_get(source, probes[k], &obs);
        if (obs.t != probes[k]) {
            fail("observation de l'historique");
        }
    }
}

static const char *state_text(SimState state) {
    static const char *const names[] = {"en cours", "attend", "terminée", "interrompue", "panne",
                                        "parent disparu"};
    return names[state];
}

int main(int argc, char **argv) {
    Source source;
    if (argc != 5 || source_attach(&source, atoi(argv[2])) != 0) {
        fail("rattachement");
    }
    char path[4096];
    snprintf(path, sizeof path, "%s/direct.obs", argv[4]);
    ObsWriter writer;
    if (obs_writer_open(&writer, path, &source.topo) != 0) {
        fail("ouverture de direct.obs");
    }
    long pause_after = number("VISU_PAUSE"), stop_after = number("VISU_ARRET");

    static Observation obs;
    while (!source.ended) {
        if (source.count == pause_after) {
            pause_after = -1;
            SimState state;
            while ((state = source_state(&source)) == SIM_RUNNING || state == SIM_WAITING) {
                sleep_1ms();
            }
            fprintf(stderr, "après la pause : %s, avance %ld\n", state_text(state),
                    source_lead(&source));
        }
        if (source_lead(&source) > OBS_SLOTS) {
            fail("avance supérieure à K_obs");
        }
        if (!source_pull(&source)) {
            sleep_1ms();
            continue;
        }
        check_history(&source);
        source_get(&source, source.count - 1, &obs);
        obs_writer_put(&writer, &obs);
        if (source.count == stop_after) {
            if (!source_can_stop(&source)) {
                fail("arrêt impossible");
            }
            source_stop(&source);
            if (source_can_stop(&source)) {
                fail("arrêt encore possible après la demande");
            }
        }
    }
    if (source_pull(&source)) {
        fail("lecture après la fin");
    }
    check_history(&source);   /* le marqueur n'a rien écrasé */
    if (stop_after >= 0) {
        /* Le parent attend notre fin : un second SIGINT nous terminerait par SIGTERM (P1). */
        source_stop(&source);
        nanosleep(&(struct timespec){0, 200000000L}, NULL);
    }
    SimState state = source_state(&source);
    fprintf(stderr, "fin : %s, %ld observations, %ld gardées\n", state_text(state), source.count,
            source.count - source.first);
    int cause = source.end_cause;
    if (obs_writer_close(&writer, cause) != 0) {
        fail("écriture de direct.obs");
    }
    source_free(&source);
    return cause == OBS_END_NONE ? 2 : 0;
}
