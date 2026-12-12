#ifndef SOURCE_H
#define SOURCE_H

#include "observ.h"

/* Source d'observations de visu, version « fichier » (G3) : tout le fichier est lu au départ. */

/* Résultat de la lecture, mêmes codes que obs_dump (docs/format_observation.md). */
enum { SOURCE_COMPLETE = 0, SOURCE_INVALID = 1, SOURCE_TRUNCATED = 2 };

typedef struct {
    ObsTopology topo;
    bool has_topology;       /* faux si le fichier est coupé avant la fin de la topologie */
    long count;              /* observations lues */
    int end_cause;           /* cause de fin du marqueur ; OBS_END_NONE si tronqué */
    const char *error;       /* raison, si SOURCE_INVALID */
    /* Observations compactes : en-tête et véhicules décrits seulement, à la suite. */
    unsigned char *bytes;
    size_t size, capacity;
    size_t *offsets;         /* début de chaque observation dans bytes */
    long offset_capacity;
} Source;

/* Lit tout le fichier. Renvoie SOURCE_COMPLETE, SOURCE_INVALID ou SOURCE_TRUNCATED ; dans ce
   dernier cas, les observations lues avant la coupure sont disponibles. */
int source_load(Source *source, const char *path);
/* Observation d'indice index, 0 ≤ index < count. */
void source_get(const Source *source, long index, Observation *obs);
void source_free(Source *source);

#endif /* SOURCE_H */
