/* Rôle : passerelle commune de sortie des observations (-r et -g).
 * Décisions : D35, D36.
 * Invariants : fichier -r toujours écrit avant publication sur le tampon -g.
 * Fonctions clés : feed_open, feed_publish, feed_close.
 */
#define _POSIX_C_SOURCE 200809L /* nanosleep avec -std=c11 */

#include "obs/feed.h"
#include "obs/cmdbus.h"
#include "se/interrupt.h"
#include <time.h>
#include <unistd.h>

int feed_open(Feed *feed, const Params *params, const Options *options) {
    assert(feed != NULL && params != NULL && options != NULL);

    feed->recording = false;
    feed->displaying = false;
    feed->cmd_fd = -1;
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
        int fds[2];
        if (cmd_open(fds) != 0) {
            feed_close(feed, OBS_END_FAULT);
            return -1;
        }
        int launched = bus_launch(&feed->bus, &topo, options->consumer, options->dir, fds[1]);
        close(fds[1]);
        if (launched != 0) {
            cmd_close(fds[0]);
            feed_close(feed, OBS_END_FAULT);
            return -1;
        }
        feed->cmd_fd = fds[0];
        feed->bus.stop_on_close = params->steps == 0;
        feed->displaying = true;
    }
    return 0;
}

int feed_step_begin(Feed *feed, Params *params, long t, FILE *log) {
    assert(feed != NULL && params != NULL && log != NULL);
    if (!feed->displaying || feed->cmd_fd < 0) {
        return FEED_STEP;
    }
    for (;;) {
        CmdMsg msg;
        while (cmd_receive(feed->cmd_fd, &msg)) {
            if (msg.type == CMD_STOP) {
                fprintf(stderr, "commande à t = %ld : arrêt\n", t);
                return FEED_STOP;
            }
            if (msg.type == CMD_RESET) {
                fprintf(stderr, "commande à t = %ld : réinitialisation\n", t);
                return FEED_RESET;
            }
            if (cmd_apply(params, &msg)) {
                fprintf(stderr, "commande à t = %ld : %s=%g\n", t, cmd_name(msg.type), msg.value);
                fprintf(log, "# commande t=%ld %s=%g\n", t, cmd_name(msg.type), msg.value);
            }
        }
        if (params->steps != 0 || interrupt_count > 0) {
            return FEED_STEP;
        }
        if (!bus_alive(&feed->bus)) {
            return FEED_STOP;
        }
        if (bus_lead(&feed->bus) < LIVE_LEAD) {
            return FEED_STEP;
        }
        nanosleep(&(struct timespec){0, 10000000L}, NULL);
    }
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
        if (feed->cmd_fd >= 0) {
            cmd_close(feed->cmd_fd);
            feed->cmd_fd = -1;
        }
        feed->displaying = false;
    }
    return status;
}
