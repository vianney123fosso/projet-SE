/* Rôle : observations depuis un fichier ou le tampon.
 * Décisions : D33, D35, D41.
 * Invariants : sans raylib.
 * Fonctions clés : source_*.
 */
#define _POSIX_C_SOURCE 200809L /* kill avec -std=c11 */

#include "source.h"
#include <signal.h>
#include <stdlib.h>
#include <string.h>

static void *grow(void *block, size_t size) {
    void *bigger = realloc(block, size);
    if (bigger == NULL) {
        fprintf(stderr, "erreur : mémoire insuffisante (%zu octets)\n", size);
        exit(1);
    }
    return bigger;
}

static void append(Source *source, const Observation *obs) {
    size_t length = OBS_HEADER_SIZE + (size_t)obs->count * sizeof obs->vehicles[0];
    if (source->size + length > source->capacity) {
        source->capacity = 2 * (source->size + length);
        source->bytes = grow(source->bytes, source->capacity);
    }
    if (source->count == source->offset_capacity) {
        source->offset_capacity = source->offset_capacity == 0 ? 1024 : 2 * source->offset_capacity;
        source->offsets =
            grow(source->offsets, (size_t)source->offset_capacity * sizeof source->offsets[0]);
    }
    memcpy(source->bytes + source->size, obs, length);
    source->offsets[source->count] = source->size;
    source->size += length;
    source->count++;
}

int source_load(Source *source, const char *path) {
    assert(source != NULL && path != NULL);
    memset(source, 0, sizeof *source);
    source->cmd_fd = -1;

    ObsReader reader;
    Observation obs;
    int result = obs_reader_open(&reader, path);
    source->has_topology = result == OBS_READ_OBSERVATION;
    if (source->has_topology) {
        source->topo = reader.topo;
    }
    while (result == OBS_READ_OBSERVATION) {
        result = obs_reader_next(&reader, &obs);
        if (result == OBS_READ_OBSERVATION) {
            append(source, &obs);
        }
    }
    obs_reader_close(&reader);

    switch (result) {
    case OBS_READ_END:
        source->end_cause = obs.end_cause;
        return SOURCE_COMPLETE;
    case OBS_READ_TRUNCATED:
        return SOURCE_TRUNCATED;
    default:
        source->error = reader.error;
        return SOURCE_INVALID;
    }
}

int source_attach(Source *source, int fd) {
    assert(source != NULL);
    memset(source, 0, sizeof *source);
    source->cmd_fd = -1;
    if (tap_attach(&source->tap, fd) != 0) {
        return -1;
    }
    source->live = true;
    source->topo = source->tap.shared->topo;
    source->has_topology = true;
    source->history = grow(NULL, SOURCE_HISTORY * sizeof source->history[0]);
    return 0;
}

bool source_pull(Source *source) {
    assert(source != NULL && source->live);
    if (source->ended) {
        return false;
    }
    /* Copie intermédiaire : le marqueur de fin ne doit pas écraser la plus ancienne. */
    static Observation obs;
    switch (tap_next(&source->tap, &obs, 0)) {
    case TAP_OBSERVATION:
        /* t = 0 après d'autres observations : réinitialisation, l'historique est vidé. */
        if (obs.t == 0 && source->count > 0) {
            source->first = 0;
            source->count = 0;
            source->restarts++;
        }
        source->history[source->count % SOURCE_HISTORY] = obs;
        source->count++;
        if (source->count - source->first > SOURCE_HISTORY) {
            source->first++;
        }
        return true;
    case TAP_END:
        source->end_cause = obs.end_cause;
        source->ended = true;
        return false;
    case TAP_ORPHAN:
        source->ended = true;
        return false;
    default:
        return false;
    }
}

long source_lead(const Source *source) {
    assert(source != NULL && source->live);
    return (long)(atomic_load(&source->tap.shared->written) - source->tap.read);
}

SimState source_state(const Source *source) {
    assert(source != NULL && source->live);
    /* end_cause est écrit avant le marqueur : l'état est connu même en pause, quand il reste
       des observations à lire. */
    switch (atomic_load(&source->tap.shared->end_cause)) {
    case OBS_END_NORMAL: return SIM_FINISHED;
    case OBS_END_INTERRUPTED: return SIM_INTERRUPTED;
    case OBS_END_FAULT: return SIM_FAULT;
    default: break;
    }
    if (!tap_parent_alive(&source->tap)) {
        return SIM_ORPHAN;
    }
    return source_lead(source) == OBS_SLOTS ? SIM_WAITING : SIM_RUNNING;
}

bool source_can_stop(const Source *source) {
    SimState state = source_state(source);
    return !source->stop_sent && (state == SIM_RUNNING || state == SIM_WAITING);
}

void source_stop(Source *source) {
    assert(source != NULL && source->live);
    /* Un second SIGINT fermerait l'affichage (P1) : un seul envoi. */
    if (!source_can_stop(source) || !tap_parent_alive(&source->tap)) {
        return;
    }
    source->stop_sent = true;
    if (kill(source->tap.shared->parent_pid, SIGINT) != 0) {
        perror("kill");
    }
}

void source_get(const Source *source, long index, Observation *obs) {
    assert(source != NULL && obs != NULL);
    assert(index >= source->first && index < source->count);

    if (source->live) {
        *obs = source->history[index % SOURCE_HISTORY];
        return;
    }
    const unsigned char *start = source->bytes + source->offsets[index];
    memset(obs, 0, sizeof *obs);
    memcpy(obs, start, OBS_HEADER_SIZE);
    memcpy(obs->vehicles, start + OBS_HEADER_SIZE, (size_t)obs->count * sizeof obs->vehicles[0]);
}

const Observation *source_peek(const Source *source, long index) {
    assert(source != NULL && index >= source->first && index < source->count);
    if (source->live) {
        return &source->history[index % SOURCE_HISTORY];
    }
    /* Chaque enregistrement compact commence à un multiple de 8. */
    return (const Observation *)(const void *)(source->bytes + source->offsets[index]);
}

long source_window_start(const Source *source, long index, long span) {
    assert(source != NULL && index >= source->first && index < source->count && span >= 0);
    long start = index;
    int64_t t = source_peek(source, index)->t;
    while (start > source->first && index - start < span &&
           source_peek(source, start - 1)->t == t - 1) {
        start--;
        t--;
    }
    return start;
}

bool source_send(Source *source, int type, double value) {
    assert(source != NULL);
    return source->live && !source->ended && source->cmd_fd >= 0 &&
           cmd_send(source->cmd_fd, type, value);
}

void source_free(Source *source) {
    assert(source != NULL);
    free(source->bytes);
    free(source->offsets);
    source->bytes = NULL;
    source->offsets = NULL;
    free(source->history);
    source->history = NULL;
    if (source->live) {
        tap_detach(&source->tap);
        source->live = false;
    }
    source->first = 0;
    source->count = 0;
}
