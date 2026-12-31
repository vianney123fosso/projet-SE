/* Rôle : format binaire des observations (version 2) pour fichiers .obs et tampon partagé.
 * Décisions : D35, D40.
 * Invariants : aucun padding caché (static_assert), memset à 0 avant remplissage.
 * Fonctions clés : topology_build, obs_build, obs_build_end, obs_writer_*, obs_reader_*.
 */
#ifndef OBS_OBSERV_H
#define OBS_OBSERV_H

#include "../modele/sim.h"
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

/* Format des observations, version 6 (D35, tâche 13) : docs/format_observation.md. */
#define OBS_MAGIC   0x3153424Fu   /* "OBS1" en mémoire, petit-boutiste */
#define OBS_VERSION 6

enum { OBS_LAST = 1 };                          /* drapeau du marqueur de fin */
enum { OBS_SW_RING_PRIORITY = 1, OBS_SW_EXIT_LAP = 2, OBS_SW_FOLD_LAP = 4,
       OBS_SW_GUARANTEE = 8, OBS_SW_TOLERANT = 16, OBS_SW_ANTIFAMINE = 32, OBS_SW_C3 = 64 };  /* switches */
enum { OBS_VEH_AMBULANCE = 2, OBS_VEH_YIELDING = 4 };   /* drapeaux d'un véhicule */
/* État dynamique (tâche 11), dans les bits 8 à 10 de ObsVehicle.flags : lire par obs_veh_state. */
typedef enum {
    VEH_ST_FLUID,       /* v >= 2 */
    VEH_ST_SLOW,        /* v = 1, ou v = 0 depuis moins de FAMINE_WAIT_STEPS pas */
    VEH_ST_FAMINE,      /* v = 0 depuis au moins FAMINE_WAIT_STEPS pas */
    VEH_ST_DEADLOCK     /* voie d'anneau pleine et entièrement à l'arrêt */
} VehState;
#define OBS_VEH_STATE_SHIFT 8
#define OBS_VEH_STATE_MASK (3 << OBS_VEH_STATE_SHIFT)
enum {                                          /* causes de fin */
    OBS_END_NONE = 0,
    OBS_END_NORMAL = 1,
    OBS_END_INTERRUPTED = 2,
    OBS_END_FAULT = 3
};

typedef struct {
    float x, y, angle;
    int32_t kind, lane, branch, next, alt_next;
} ObsCell;

typedef struct {
    uint32_t magic, version;
    int32_t cell_count, v_max, ring;
    int32_t lanes;       /* 1 en T6 */
    int32_t branches;    /* 0 en T6 */
    int32_t pad;         /* 0 ; rend explicite le remplissage avant seed */
    uint64_t seed;
    ObsCell cells[MAX_CELLS];   /* au-delà de cell_count : à zéro */
} ObsTopology;

typedef struct {
    int64_t id;
    int32_t cell, v, lane, dest, wait_steps, flags;
} ObsVehicle;

typedef struct {
    int64_t t;
    int64_t arrivals, entries, exits, lost, passages;
    int32_t queue, active;
    int32_t processes;   /* processus véhicules vivants ; 0 pour sim */
    int32_t flags;       /* OBS_LAST dans le marqueur de fin, 0 sinon */
    int32_t count;       /* véhicules décrits */
    int32_t end_cause;   /* cause dans le marqueur de fin, 0 sinon */
    double alpha, p, gamma;  /* réglages en vigueur pendant le pas qui mène à t */
    int32_t queue_max;
    int32_t switches;    /* OBS_SW_* ; témoin au giratoire : 0 */
    double beta;
    int32_t ring_int, ring_ext;   /* giratoire : véhicules sur chaque voie d'anneau */
    int32_t inner_cycle;          /* 1 : voie intérieure pleine et à l'arrêt (R69) */
    int32_t pad3;
    int64_t amb_arrivals, amb_exits;   /* ambulances entrées, sorties */
    double amb_avg_time;               /* temps de parcours moyen des ambulances sorties */
    int32_t amb_active;                /* ambulances actives */
    int32_t amb_blocked;               /* ambulances ralenties derrière un véhicule normal sans priorité */
    int32_t ped_queue[PED_FLOWS], ped_wave[PED_FLOWS], ped_half[PED_FLOWS];
    int64_t ped_crossed, ped_lost;
    ObsVehicle vehicles[MAX_VEHICLES];   /* triés par id croissant */
} Observation;

#define OBS_HEADER_SIZE offsetof(Observation, vehicles)

static inline VehState obs_veh_state(const ObsVehicle *car) {
    return (VehState)((car->flags & OBS_VEH_STATE_MASK) >> OBS_VEH_STATE_SHIFT);
}

/* Tailles sous Linux x86-64 avec gcc : un remplissage caché casserait la compilation. */
static_assert(sizeof(ObsCell) == 32, "taille de ObsCell");
static_assert(sizeof(ObsTopology) == 40 + 32 * MAX_CELLS, "taille de ObsTopology");
static_assert(sizeof(ObsVehicle) == 32, "taille de ObsVehicle");
static_assert(OBS_HEADER_SIZE == 272, "en-tête de Observation");
static_assert(sizeof(Observation) == 272 + 32 * MAX_VEHICLES, "taille de Observation");

/* Topologie de la route ou de l'anneau à partir de params (ou du graphe). */
void topology_build(ObsTopology *topo, const Params *params);
void topology_from_graph(ObsTopology *topo, const Graph *g, const Params *params);

/* Observation de l'état à t. processes : processus véhicules vivants, 0 pour sim. */
void obs_build(Observation *obs, const State *state, int processes);
/* Marqueur de fin : aucun véhicule, t = dernier t publié (-1 si aucun). */
void obs_build_end(Observation *end, int cause, int64_t t);

/* Écriture d'un fichier .obs. */
typedef struct {
    FILE *file;
    const char *path;
    int64_t last_t;      /* dernier t écrit, -1 si aucun */
} ObsWriter;

int obs_writer_open(ObsWriter *writer, const char *path, const ObsTopology *topo);
void obs_writer_put(ObsWriter *writer, const Observation *obs);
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

int obs_reader_open(ObsReader *reader, const char *path);
int obs_reader_next(ObsReader *reader, Observation *obs);
void obs_reader_close(ObsReader *reader);

#endif /* OBS_OBSERV_H */
