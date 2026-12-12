#ifndef OBSERV_H
#define OBSERV_H

#include "sim.h"
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* Format des observations, version 1 (D35) : docs/format_observation.md. Le même en mémoire
   (tampon partagé) et dans les fichiers .obs. Toute structure est mise à zéro avant d'être
   remplie. Tout changement augmente OBS_VERSION. */
#define OBS_MAGIC   0x3153424Fu   /* "OBS1" en mémoire, petit-boutiste */
#define OBS_VERSION 1

enum { CELL_ROAD = 0, CELL_RING = 1 };          /* types de cellule */
enum { OBS_LAST = 1 };                          /* drapeau du marqueur de fin */
enum {                                          /* causes de fin */
    OBS_END_NONE = 0,
    OBS_END_NORMAL = 1,
    OBS_END_INTERRUPTED = 2,
    OBS_END_FAULT = 3
};

typedef struct {
    float x, y;          /* coordonnées de dessin, en unités de cellule */
    int32_t kind;        /* CELL_ROAD, CELL_RING */
    int32_t next;        /* cellule suivante, −1 si sortie */
} ObsCell;

typedef struct {
    uint32_t magic, version;
    int32_t cell_count, v_max, ring;
    int32_t pad;         /* 0 ; rend explicite le remplissage avant seed */
    uint64_t seed;
    ObsCell cells[ROAD_LENGTH_MAX];   /* au-delà de cell_count : à zéro */
} ObsTopology;

typedef struct {
    int64_t id;
    int32_t cell, v;
} ObsVehicle;

typedef struct {
    int64_t t;
    int64_t arrivals, entries, exits, lost, passages;
    int32_t queue, active;
    int32_t processes;   /* processus véhicules vivants ; 0 pour sim */
    int32_t flags;       /* OBS_LAST dans le marqueur de fin, 0 sinon */
    int32_t count;       /* véhicules décrits */
    int32_t end_cause;   /* cause dans le marqueur de fin, 0 sinon */
    ObsVehicle vehicles[ROAD_LENGTH_MAX];   /* triés par id croissant */
} Observation;

#define OBS_HEADER_SIZE offsetof(Observation, vehicles)

/* Tailles sous Linux x86-64 avec gcc : un remplissage caché casserait la compilation. */
static_assert(sizeof(ObsCell) == 16, "taille de ObsCell");
static_assert(sizeof(ObsTopology) == 32 + 16 * ROAD_LENGTH_MAX, "taille de ObsTopology");
static_assert(sizeof(ObsVehicle) == 16, "taille de ObsVehicle");
static_assert(OBS_HEADER_SIZE == 72, "en-tête de Observation");
static_assert(sizeof(Observation) == 72 + 16 * ROAD_LENGTH_MAX, "taille de Observation");

/* Topologie de la route ou de l'anneau (topo.c). */
void topology_build(ObsTopology *topo, const Params *params);

/* Observation de l'état à t. processes : processus véhicules vivants, 0 pour sim. */
void obs_build(Observation *obs, const State *state, int processes);
/* Marqueur de fin : aucun véhicule, t = dernier t publié (−1 si aucun). */
void obs_build_end(Observation *end, int cause, int64_t t);

/* Écriture d'un fichier .obs. */
typedef struct {
    FILE *file;
    const char *path;
    int64_t last_t;      /* dernier t écrit, −1 si aucun */
} ObsWriter;

/* Ouvre path et écrit la topologie. Renvoie 0, ou −1 après un message perror. */
int obs_writer_open(ObsWriter *writer, const char *path, const ObsTopology *topo);
void obs_writer_put(ObsWriter *writer, const Observation *obs);
/* Écrit le marqueur de fin, sauf si cause = OBS_END_NONE (enregistrement interrompu), puis
   ferme. Renvoie 0, ou −1 si une écriture a échoué. */
int obs_writer_close(ObsWriter *writer, int cause);

/* Lecture d'un fichier .obs. */
enum {
    OBS_READ_OBSERVATION,   /* une observation lue */
    OBS_READ_END,           /* marqueur de fin lu, et rien après */
    OBS_READ_INVALID,       /* format invalide : reader->error dit pourquoi */
    OBS_READ_TRUNCATED      /* fin de fichier avant le marqueur */
};

typedef struct {
    FILE *file;
    ObsTopology topo;
    bool started;        /* une observation déjà lue */
    int64_t last_t;
    const char *error;
} ObsReader;

/* Ouvre path et lit la topologie. Renvoie OBS_READ_OBSERVATION si la lecture peut continuer,
   OBS_READ_INVALID (fichier illisible compris) ou OBS_READ_TRUNCATED. */
int obs_reader_open(ObsReader *reader, const char *path);
int obs_reader_next(ObsReader *reader, Observation *obs);
void obs_reader_close(ObsReader *reader);

#endif /* OBSERV_H */
