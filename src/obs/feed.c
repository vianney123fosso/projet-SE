/* Rôle : passerelle commune de sortie des observations (-r et -g).
 * Décisions : D35, D36.
 * Invariants : fichier -r toujours écrit avant publication sur le tampon -g.
 * Fonctions clés : feed_open, feed_publish, feed_close.
 */
#include "obs/feed.h"

int feed_open(Feed *feed, const Params *params, const Options *options) {
    assert(feed != NULL && params != NULL && options != NULL);

    feed->recording = false;
    feed->displaying = false;
    if (options->record == NULL && options->consumer == NULL) {
        return 0;
    }
    ObsTopology topo;
    topology_build(&topo, params);
    if (options->record != NULL) {
        if (obs_writer_open(&feed->writer, options->record, &topo) != 0) {
            return -1;
        }
        feed->recording = true;
    }
    if (options->consumer != NULL) {
        if (bus_launch(&feed->bus, &topo, options->consumer, options->dir) != 0) {
            feed_close(feed, OBS_END_FAULT);
            return -1;
        }
        feed->displaying = true;
    }
    return 0;
}

void feed_publish(Feed *feed, const State *state, int processes) {
    assert(feed != NULL && state != NULL);
    if (!feed->recording && !feed->displaying) {
        return;
    }
    obs_build(&feed->obs, state, processes);
    if (feed->recording) {
        obs_writer_put(&feed->writer, &feed->obs);
    }
    if (feed->displaying) {
        bus_publish(&feed->bus, &feed->obs);
    }
}

int feed_close(Feed *feed, int cause) {
    assert(feed != NULL);

    int status = 0;
    if (feed->recording) {
        status = obs_writer_close(&feed->writer, cause);
        feed->recording = false;
    }
    if (feed->displaying) {
        bus_close(&feed->bus, cause);
        feed->displaying = false;
    }
    return status;
}
