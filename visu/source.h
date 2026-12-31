/* Rôle : interface de la source d'observations.
 * Décisions : D33, D35, D41.
 * Invariants : sans raylib.
 * Fonctions clés : source_*.
 */
#ifndef SOURCE_H
#define SOURCE_H

#include "obs/cmdbus.h"
#include "obs/obsbus.h"

/* Source d'observations de visu : un fichier .obs lu en entier au départ (G3), ou la ressource
   observable, lue au rythme de l'affichage (G4). L'indice d'une observation est son rang depuis
   le début de la simulation. */

/* M_obs : observations gardées en direct pour revenir en arrière (8 264 octets chacune, soit
   8,3 Mo). */
#define SOURCE_HISTORY 1000

/* Résultat de la lecture, mêmes codes que obs_dump (docs/format_observation.md). */
enum { SOURCE_COMPLETE = 0, SOURCE_INVALID = 1, SOURCE_TRUNCATED = 2 };

/* État de la simulation, en direct. */
typedef enum {
    SIM_RUNNING,
    SIM_WAITING,         /* tampon plein : le parent attend une place */
    SIM_FINISHED,
    SIM_INTERRUPTED,
    SIM_FAULT,
    SIM_ORPHAN           /* parent disparu sans marqueur */
} SimState;

typedef struct {
    ObsTopology topo;
    bool has_topology;       /* faux si le fichier est coupé avant la fin de la topologie */
    long first;              /* plus ancienne observation disponible ; 0 pour un fichier */
    long count;              /* observations lues : indices first à count − 1 disponibles */
    int end_cause;           /* cause de fin du marqueur ; OBS_END_NONE s'il n'a pas été lu */
    const char *error;       /* raison, si SOURCE_INVALID */
    /* Observations compactes : en-tête et véhicules décrits seulement, à la suite. */
    unsigned char *bytes;
    size_t size, capacity;
    size_t *offsets;         /* début de chaque observation dans bytes */
    long offset_capacity;
    /* Direct. */
    bool live;
    bool ended;              /* marqueur lu, ou parent disparu et tampon vide */
    bool stop_sent;
    long restarts;           /* réinitialisations vues : l'historique repart de l'indice 0 */
    int cmd_fd;              /* écriture des commandes (--cmd-fd), -1 sinon */
    ObsTap tap;
    Observation *history;    /* SOURCE_HISTORY places ; indice i en i mod SOURCE_HISTORY */
} Source;

/* Lit tout le fichier. Renvoie SOURCE_COMPLETE, SOURCE_INVALID ou SOURCE_TRUNCATED ; dans ce
   dernier cas, les observations lues avant la coupure sont disponibles. */
int source_load(Source *source, const char *path);
/* Direct : rattache le segment du descripteur fd. Renvoie 0, ou −1 après un message. */
int source_attach(Source *source, int fd);
/* Direct : lit une observation du tampon, sans attendre. Renvoie faux s'il n'y en a pas pour
   l'instant, ou plus (ended). */
bool source_pull(Source *source);
SimState source_state(const Source *source);
/* Observations publiées et pas encore lues (written − read), au plus OBS_SLOTS. */
long source_lead(const Source *source);
/* Vrai si l'arrêt peut être demandé ; source_stop envoie SIGINT au parent, une seule fois (D37). */
bool source_can_stop(const Source *source);
void source_stop(Source *source);

/* Observation d'indice index, first ≤ index < count. */
void source_get(const Source *source, long index, Observation *obs);
/* Même observation sans copie, pour les mesures : en-tête et vehicles[0..count) valides
   seulement, jusqu'au prochain source_pull. */
const Observation *source_peek(const Source *source, long index);
/* Plus ancien indice, au plus span avant index, de la même suite de t consécutifs : une
   réinitialisation (tâche 12) coupe la suite. */
long source_window_start(const Source *source, long index, long span);
/* Direct : envoie une commande au parent. Faux sans canal, après la fin, ou tube plein. */
bool source_send(Source *source, int type, double value);
void source_free(Source *source);

#endif /* SOURCE_H */
