#ifndef OBSBUS_H
#define OBSBUS_H

#include "observ.h"
#include <semaphore.h>
#include <stdatomic.h>
#include <sys/types.h>

/* Ressource observable (D34) : tampon circulaire borné entre le parent, seul producteur, et un
   consommateur lancé par fork + exec. Protocole : docs/format_observation.md. */

#ifndef OBS_SLOTS
#define OBS_SLOTS 64   /* K_obs, provisoire ; 1 dans le build de test k1 */
#endif

typedef struct {
    ObsTopology topo;
    pid_t parent_pid;              /* pid du producteur, écrit avant le lancement */
    int32_t pad;
    _Atomic int64_t written;       /* observations publiées ; écrit par le parent seul */
    _Atomic int32_t end_cause;     /* OBS_END_NONE tant que la simulation tourne */
    int32_t pad2;
    int64_t end_t;                 /* dernier t publié dans le tampon, −1 si aucun */
    sem_t empty;                   /* places libres, initialisé à OBS_SLOTS */
    sem_t full;                    /* observations publiées + marqueur, initialisé à 0 */
    Observation ring[OBS_SLOTS];
} ObsShared;

/* Côté producteur : le parent. */
typedef struct {
    ObsShared *shared;
    pid_t pid;           /* consommateur ; 0 s'il est terminé et récupéré */
} ObsBus;

/* Crée le segment et lance « program --fd N --dossier dir ». À appeler avant de créer les
   véhicules. Renvoie 0, ou −1 après un message (programme introuvable compris). */
int bus_launch(ObsBus *bus, const ObsTopology *topo, const char *program, const char *dir);
/* Publie une observation, en attendant une place si besoin. Sans effet si le consommateur est
   terminé (D38) ; observation abandonnée si un SIGINT arrive pendant l'attente (D36). */
void bus_publish(ObsBus *bus, const Observation *obs);
/* Marqueur de fin, puis attente de la fin du consommateur (un Ctrl-C le termine par SIGTERM),
   puis libération du segment. */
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

/* Rattache le segment du descripteur fd, puis ferme fd. Renvoie 0, ou −1 après un message. */
int tap_attach(ObsTap *tap, int fd);
/* Attend au plus timeout_ms (0 : sans attendre). Remplit obs si TAP_OBSERVATION ou TAP_END. */
int tap_next(ObsTap *tap, Observation *obs, int timeout_ms);
bool tap_parent_alive(const ObsTap *tap);
void tap_detach(ObsTap *tap);

#endif /* OBSBUS_H */
