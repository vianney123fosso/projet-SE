/* Rôle : interface de la lecture.
 * Décisions : D33, D35, D41.
 * Invariants : sans raylib.
 * Fonctions clés : timeline_*.
 */
#ifndef TIMELINE_H
#define TIMELINE_H

#include <stdbool.h>

/* Position dans la suite des observations, et vitesse de lecture. En direct, la suite est
   ouverte : avancer au-delà de la plus récente demande de nouvelles observations. */
typedef struct {
    long first;          /* plus ancienne observation disponible */
    long count;          /* indices first à count − 1 disponibles */
    long current;        /* observation affichée ; 0 si count = 0 */
    bool open;           /* d'autres observations peuvent arriver */
    long wanted;         /* observations à lire pour avancer d'autant */
    bool playing;
    int speed_index;
    double pending;      /* fraction de pas en attente pendant la lecture */
} Timeline;

/* Départ : première observation, en pause. */
void timeline_init(Timeline *timeline, long count);
/* Direct : suite vide et ouverte, en lecture. */
void timeline_init_live(Timeline *timeline);
/* Direct : observations à lire maintenant. Remet la demande à zéro : ce qui manque dans le
   tampon n'est pas rattrapé plus tard. */
long timeline_take_wanted(Timeline *timeline);
/* Direct : une observation vient d'être lue ; elle devient l'observation affichée. */
void timeline_extend(Timeline *timeline, long first, long count);
/* Direct : la simulation est repartie de t = 0 ; la suite est vidée. Lecture, pause et vitesse
   sont conservées. */
void timeline_restart(Timeline *timeline);
/* Direct : il n'y aura plus d'observation. */
void timeline_close(Timeline *timeline);
int timeline_speed(const Timeline *timeline);              /* pas par seconde */
void timeline_change_speed(Timeline *timeline, int delta); /* +1 ou −1 dans la liste */
/* Vrai à la dernière observation d'une suite terminée. */
bool timeline_at_end(const Timeline *timeline);
/* Lecture ou pause. Lancée à la fin, la lecture reprend de la plus ancienne. */
void timeline_toggle(Timeline *timeline);
/* Avance (delta > 0) ou recule de |delta| observations, et met en pause. */
void timeline_step(Timeline *timeline, long delta);
void timeline_first(Timeline *timeline);
/* Dernière observation disponible ; en direct, la plus récente déjà lue. Met en pause. */
void timeline_last(Timeline *timeline);
/* En lecture, avance selon le temps écoulé ; pause à la dernière observation. */
void timeline_advance(Timeline *timeline, double seconds);

#endif /* TIMELINE_H */
