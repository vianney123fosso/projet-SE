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
    int cmd_fd;          /* lecture des commandes de l'affichage, -1 sans -g */
} Feed;

int feed_open(Feed *feed, const Params *params, const Options *options);
enum {
    FEED_STOP,       /* la simulation doit s'arrêter */
    FEED_STEP,       /* faire le pas suivant */
    FEED_RESET       /* repartir de t = 0 (CMD_RESET), réglages en vigueur conservés */
};
/* Début du pas t : applique les commandes reçues (journalisées dans log) et, en mode continu,
   attend que l'affichage ait rattrapé. Les commandes qui suivent un CMD_RESET restent dans le
   tube. Renvoie FEED_*. */
int feed_step_begin(Feed *feed, Params *params, long t, FILE *log);
void feed_publish(Feed *feed, const State *state, int processes);
int feed_close(Feed *feed, int cause);

#endif /* OBS_FEED_H */
