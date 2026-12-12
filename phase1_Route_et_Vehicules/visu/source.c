#include "source.h"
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

void source_get(const Source *source, long index, Observation *obs) {
    assert(source != NULL && obs != NULL);
    assert(index >= 0 && index < source->count);

    const unsigned char *start = source->bytes + source->offsets[index];
    memset(obs, 0, sizeof *obs);
    memcpy(obs, start, OBS_HEADER_SIZE);
    memcpy(obs->vehicles, start + OBS_HEADER_SIZE, (size_t)obs->count * sizeof obs->vehicles[0]);
}

void source_free(Source *source) {
    assert(source != NULL);
    free(source->bytes);
    free(source->offsets);
    source->bytes = NULL;
    source->offsets = NULL;
    source->count = 0;
}
