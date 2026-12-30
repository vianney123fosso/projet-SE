/* Rôle : tampon circulaire partagé entre parent producteur et consommateur (-g).
 * Décisions : D34, D36, D38.
 * Invariants : written incrémenté avant sem_post(full), atomic_is_lock_free vérifié.
 * Fonctions clés : bus_launch, bus_publish, bus_close, tap_attach, tap_next, tap_detach.
 */
#ifndef OBS_OBSBUS_H
#define OBS_OBSBUS_H

#include "../config.h"
#include "observ.h"
#include <semaphore.h>
#include <stdatomic.h>
#include <sys/types.h>

typedef struct {
    ObsTopology topo;
    pid_t parent_pid;              /* pid du producteur, écrit avant le lancement */
    int32_t pad;
    _Atomic int64_t written;       /* observations publiées ; écrit par le parent seul */
    _Atomic int32_t end_cause;     /* OBS_END_NONE tant que la simulation tourne */
    int32_t pad2;
    int64_t end_t;                 /* dernier t publié dans le tampon, -1 si aucun */
    sem_t empty;                   /* places libres, initialisé à OBS_SLOTS */
    sem_t full;                    /* observations publiées + marqueur, initialisé à 0 */
    Observation ring[OBS_SLOTS];
} ObsShared;

/* Côté producteur : le parent. */
typedef struct {
    ObsShared *shared;
    pid_t pid;           /* consommateur ; 0 s'il est terminé et récupéré */
    bool stop_on_close;  /* -T 0 : la fermeture de l'affichage arrête la simulation */
} ObsBus;

int bus_launch(ObsBus *bus, const ObsTopology *topo, const char *program, const char *dir,
               int cmd_fd);
/* Faux dès que le consommateur est terminé (et récupéré). */
bool bus_alive(ObsBus *bus);
/* Observations publiées et pas encore lues. */
int bus_lead(const ObsBus *bus);
void bus_publish(ObsBus *bus, const Observation *obs);
void bus_close(ObsBus *bus, int cause);

/* Côté consommateur : obs_dump, visu. */
enum {
    TAP_NOTHING,         /* rien à lire pour l'instant */
    TAP_OBSERVATION,     /* une observation lue */
    TAP_END,             /* marqueur de fin lu */
    TAP_ORPHAN           /* parent disparu sans marqueur, tout le reste est lu */
};

typedef struct {
    ObsShared *shared;
    int64_t read;        /* observations lues */
    int64_t last_t;
} ObsTap;

int tap_attach(ObsTap *tap, int fd);
int tap_next(ObsTap *tap, Observation *obs, int timeout_ms);
bool tap_parent_alive(const ObsTap *tap);
void tap_detach(ObsTap *tap);

#endif /* OBS_OBSBUS_H */
