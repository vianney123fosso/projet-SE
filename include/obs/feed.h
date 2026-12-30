/* Rôle : sortie unifiée des observations (-r fichier.obs et -g programme).
 * Décisions : D35, D36.
 * Invariants : sans -r ni -g, aucun effet ; indépendant de sim vs sim_proc.
 * Fonctions clés : feed_open, feed_publish, feed_close.
 */
#ifndef OBS_FEED_H
#define OBS_FEED_H

#include "../io/cli.h"
#include "obsbus.h"
#include "observ.h"

typedef struct {
    bool recording;
    bool displaying;
    ObsWriter writer;
    ObsBus bus;
    Observation obs;     /* observation en cours de publication */
} Feed;

int feed_open(Feed *feed, const Params *params, const Options *options);
void feed_publish(Feed *feed, const State *state, int processes);
int feed_close(Feed *feed, int cause);

#endif /* OBS_FEED_H */
