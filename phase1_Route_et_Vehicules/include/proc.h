#ifndef PROC_H
#define PROC_H

#include "sim.h"
#include <semaphore.h>
#include <sys/types.h>

/* Segment partagé (D24), créé par le parent avant tout fork. L'état `state` pointe dans ce
   même segment : les fonctions du pas séquentiel (sim.c) sont réutilisées telles quelles. */
typedef struct {
    Params params;
    State state;
    Vehicle vehicles[ROAD_LENGTH_MAX];   /* réserve, N_MAX = L (D19) */
    int occ[ROAD_LENGTH_MAX];            /* grille à t (D18) */
    int vnew[ROAD_LENGTH_MAX];           /* nouvelles vitesses, une case par emplacement */
    long order_before[ROAD_LENGTH_MAX];  /* contrôle V2 (parent) */
    long order_after[ROAD_LENGTH_MAX];
    pid_t pid[ROAD_LENGTH_MAX];          /* processus de chaque emplacement actif */
    sem_t go[ROAD_LENGTH_MAX];           /* parent -> véhicule de l'emplacement s (D25) */
    sem_t done;                          /* véhicules -> parent (D25) */
    int finish;                          /* 1 : les véhicules doivent se terminer */
    int alive;                           /* processus véhicules créés et pas encore attendus */
    long fork_failures;                  /* echecs_fork */
} Shared;

/* Crée le segment et les sémaphores. Renvoie NULL après un message perror. */
Shared *proc_create(const Params *params);
/* Crée les processus de la configuration de départ (D30). Renvoie 0, ou −1 si un fork échoue. */
int proc_start(Shared *shared);
/* Pose un véhicule en x (tests) et crée son processus. Renvoie l'emplacement, ou −1. */
int proc_place(Shared *shared, int x, int v);
/* Un pas complet (protocole du §4 de la spec de la phase 3). Renvoie 0, ou −1 (erreur
   système, message déjà écrit). */
int proc_step(Shared *shared);

/* Fin, en étapes : le consommateur des observations est récupéré entre la fin des véhicules et
   le contrôle V12 (spec de la tâche 5, §4). */
/* Termine et attend tous les véhicules, entre deux pas. Renvoie 0 ou −1. */
int proc_stop_vehicles(Shared *shared);
/* Après une erreur (panne d'un véhicule) : tue et récupère les véhicules. */
void proc_kill_vehicles(Shared *shared);
/* V12 : plus aucun processus fils, consommateur compris. Renvoie 0, ou −1 après un message. */
int proc_check_no_child(void);
void proc_release(Shared *shared);

/* Enchaînements sans consommateur (tests). proc_destroy : stop, V12, release. Renvoie 0 ou −1.
   proc_abort : kill, release. */
int proc_destroy(Shared *shared);
void proc_abort(Shared *shared);

#endif /* PROC_H */
