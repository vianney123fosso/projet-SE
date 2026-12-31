/* Rôle : lecture, pause et pas à pas.
 * Décisions : D33, D35, D41.
 * Invariants : sans raylib.
 * Fonctions clés : timeline_*.
 */
#include "timeline.h"
#include <assert.h>
#include <stddef.h>

/* Vitesses de lecture provisoires (consignes de la tâche 5, étape 6). */
static const int SPEEDS[] = {1, 2, 5, 10, 20, 60};
#define SPEED_COUNT ((int)(sizeof SPEEDS / sizeof SPEEDS[0]))
#define DEFAULT_SPEED 2

static void go_to(Timeline *timeline, long index) {
    if (index > timeline->count - 1) {
        if (timeline->open) {
            timeline->wanted += index - (timeline->count - 1);
        }
        index = timeline->count - 1;
    }
    timeline->current = index < timeline->first ? timeline->first : index;
}

void timeline_init(Timeline *timeline, long count) {
    assert(timeline != NULL && count >= 0);
    timeline->first = 0;
    timeline->count = count;
    timeline->current = 0;
    timeline->open = false;
    timeline->wanted = 0;
    timeline->playing = false;
    timeline->speed_index = DEFAULT_SPEED;
    timeline->pending = 0.0;
}

void timeline_init_live(Timeline *timeline) {
    timeline_init(timeline, 0);
    timeline->open = true;
    timeline->playing = true;
    timeline->wanted = 1;   /* l'état initial, sans attendre */
}

long timeline_take_wanted(Timeline *timeline) {
    assert(timeline != NULL);
    long wanted = timeline->wanted;
    timeline->wanted = 0;
    return wanted;
}

void timeline_extend(Timeline *timeline, long first, long count) {
    assert(timeline != NULL && timeline->open);
    assert(count == timeline->count + 1 && first >= timeline->first && first < count);
    timeline->first = first;
    timeline->count = count;
    timeline->current = count - 1;
}

void timeline_restart(Timeline *timeline) {
    assert(timeline != NULL && timeline->open);
    timeline->first = 0;
    timeline->count = 0;
    timeline->current = 0;
    timeline->wanted = 0;
    timeline->pending = 0.0;
}

void timeline_close(Timeline *timeline) {
    assert(timeline != NULL);
    timeline->open = false;
    timeline->wanted = 0;
    if (timeline_at_end(timeline)) {
        timeline->playing = false;
    }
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
    return !timeline->open && timeline->current >= timeline->count - 1;
}

void timeline_toggle(Timeline *timeline) {
    assert(timeline != NULL);
    timeline->playing = !timeline->playing && (timeline->open || timeline->count - timeline->first > 1);
    timeline->pending = 0.0;
    if (timeline->playing && timeline_at_end(timeline)) {
        timeline->current = timeline->first;
    }
}

void timeline_step(Timeline *timeline, long delta) {
    assert(timeline != NULL);
    timeline->playing = false;
    go_to(timeline, timeline->current + delta);
}

void timeline_first(Timeline *timeline) {
    assert(timeline != NULL);
    go_to(timeline, timeline->first);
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
