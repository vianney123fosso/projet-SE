#ifndef FEED_H
#define FEED_H

#include "cli.h"
#include "observ.h"
#include "obsbus.h"

/* Sortie des observations, commune à sim et sim_proc (D36) : fichier -r, puis tampon du
   consommateur -g. Sans -r ni -g, aucune de ces fonctions n'a d'effet. */
typedef struct {
    bool recording;
    bool displaying;
    ObsWriter writer;
    ObsBus bus;
    Observation obs;     /* observation en cours de publication */
} Feed;

/* Ouvre le fichier et lance le consommateur, avant de créer les véhicules. Renvoie 0, ou −1
   après un message. */
int feed_open(Feed *feed, const Params *params, const Options *options);
/* Publie l'état à t. processes : processus véhicules vivants, 0 pour sim. */
void feed_publish(Feed *feed, const State *state, int processes);
/* Fin, quelle que soit la cause (OBS_END_…) : marqueur et fermeture du fichier, marqueur du
   tampon, attente du consommateur. Renvoie 0, ou −1 si le fichier est incomplet. */
int feed_close(Feed *feed, int cause);

#endif /* FEED_H */
