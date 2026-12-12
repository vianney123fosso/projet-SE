#ifndef FEED_H
#define FEED_H

#include "observ.h"

/* Sortie des observations, commune à sim et sim_proc (D36) : fichier -r. */
typedef struct {
    bool recording;
    ObsWriter writer;
    Observation obs;     /* observation en cours de publication */
} Feed;

/* record : fichier de l'option -r, ou NULL. Renvoie 0, ou −1 après un message. */
int feed_open(Feed *feed, const Params *params, const char *record);
/* Publie l'état à t. processes : processus véhicules vivants, 0 pour sim. */
void feed_publish(Feed *feed, const State *state, int processes);
/* Fin, quelle que soit la cause (OBS_END_…) : marqueur de fin, fermeture. Renvoie 0 ou −1. */
int feed_close(Feed *feed, int cause);

#endif /* FEED_H */
