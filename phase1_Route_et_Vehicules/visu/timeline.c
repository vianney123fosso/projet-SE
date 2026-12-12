#include "timeline.h"
#include <assert.h>
#include <stddef.h>

/* Vitesses de lecture provisoires (consignes de la tâche 5, étape 6). */
static const int SPEEDS[] = {1, 2, 5, 10, 20, 60};
#define SPEED_COUNT ((int)(sizeof SPEEDS / sizeof SPEEDS[0]))
#define DEFAULT_SPEED 2

static void go_to(Timeline *timeline, long index) {
    if (index > timeline->count - 1) {
        index = timeline->count - 1;
    }
    timeline->current = index < 0 ? 0 : index;
}

void timeline_init(Timeline *timeline, long count) {
    assert(timeline != NULL && count >= 0);
    timeline->count = count;
    timeline->current = 0;
    timeline->playing = false;
    timeline->speed_index = DEFAULT_SPEED;
    timeline->pending = 0.0;
}

int timeline_speed(const Timeline *timeline) {
    assert(timeline != NULL);
    return SPEEDS[timeline->speed_index];
}

void timeline_change_speed(Timeline *timeline, int delta) {
    assert(timeline != NULL);
    int index = timeline->speed_index + delta;
    if (index >= 0 && index < SPEED_COUNT) {
        timeline->speed_index = index;
    }
}

bool timeline_at_end(const Timeline *timeline) {
    assert(timeline != NULL);
    return timeline->current >= timeline->count - 1;
}

void timeline_toggle(Timeline *timeline) {
    assert(timeline != NULL);
    timeline->playing = !timeline->playing && timeline->count > 1;
    timeline->pending = 0.0;
    if (timeline->playing && timeline_at_end(timeline)) {
        timeline->current = 0;
    }
}

void timeline_step(Timeline *timeline, long delta) {
    assert(timeline != NULL);
    timeline->playing = false;
    go_to(timeline, timeline->current + delta);
}

void timeline_first(Timeline *timeline) {
    assert(timeline != NULL);
    go_to(timeline, 0);
    timeline->pending = 0.0;
}

void timeline_last(Timeline *timeline) {
    assert(timeline != NULL);
    timeline->playing = false;
    go_to(timeline, timeline->count - 1);
}

void timeline_advance(Timeline *timeline, double seconds) {
    assert(timeline != NULL && seconds >= 0.0);
    if (!timeline->playing) {
        return;
    }
    timeline->pending += seconds * timeline_speed(timeline);
    long steps = (long)timeline->pending;
    timeline->pending -= (double)steps;
    go_to(timeline, timeline->current + steps);
    if (timeline_at_end(timeline)) {
        timeline->playing = false;
    }
}
