#ifndef TIMELINE_H
#define TIMELINE_H

#include <stdbool.h>

/* Position dans la suite des observations, et vitesse de lecture. */
typedef struct {
    long count;          /* observations disponibles */
    long current;        /* observation affichée ; 0 si count = 0 */
    bool playing;
    int speed_index;
    double pending;      /* fraction de pas en attente pendant la lecture */
} Timeline;

/* Départ : première observation, en pause. */
void timeline_init(Timeline *timeline, long count);
int timeline_speed(const Timeline *timeline);              /* pas par seconde */
void timeline_change_speed(Timeline *timeline, int delta); /* +1 ou −1 dans la liste */
bool timeline_at_end(const Timeline *timeline);
/* Lecture ou pause. Lancée à la fin, la lecture reprend du début. */
void timeline_toggle(Timeline *timeline);
/* Avance (delta > 0) ou recule de |delta| observations, et met en pause. */
void timeline_step(Timeline *timeline, long delta);
void timeline_first(Timeline *timeline);
void timeline_last(Timeline *timeline);
/* En lecture, avance selon le temps écoulé ; pause à la dernière observation. */
void timeline_advance(Timeline *timeline, double seconds);

#endif /* TIMELINE_H */
