#include "feed.h"

int feed_open(Feed *feed, const Params *params, const char *record) {
    assert(feed != NULL && params != NULL);

    feed->recording = false;
    if (record == NULL) {
        return 0;
    }
    ObsTopology topo;
    topology_build(&topo, params);
    if (obs_writer_open(&feed->writer, record, &topo) != 0) {
        return -1;
    }
    feed->recording = true;
    return 0;
}

void feed_publish(Feed *feed, const State *state, int processes) {
    assert(feed != NULL && state != NULL);
    if (!feed->recording) {
        return;
    }
    obs_build(&feed->obs, state, processes);
    obs_writer_put(&feed->writer, &feed->obs);
}

int feed_close(Feed *feed, int cause) {
    assert(feed != NULL);
    if (!feed->recording) {
        return 0;
    }
    feed->recording = false;
    return obs_writer_close(&feed->writer, cause);
}
