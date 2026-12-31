/* Rôle : synchronisation multiprocessus (un processus par véhicule) sur mémoire partagée.
 * Décisions : D23 à D26, D28, D30, D31.
 * Invariants : barrière à deux phases par pas, détection de panne par tranche WAIT_SLICE_MS.
 * Fonctions clés : proc_create, proc_start, proc_step, proc_stop_vehicles, proc_destroy.
 */
#ifndef SE_PROC_H
#define SE_PROC_H

#include "../modele/sim.h"
#include <semaphore.h>
#include <sys/types.h>

/* Segment partagé (D24), créé par le parent avant tout fork. L'état `state` pointe dans ce
   même segment : les fonctions du pas séquentiel (sim.c) sont réutilisées telles quelles. */
typedef struct {
    Params params;
    State state;
    Vehicle vehicles[MAX_VEHICLES];   /* réserve (D19, D40) */
    int occ[MAX_CELLS];               /* grille à t (D18) */
    int vnew[MAX_VEHICLES];           /* nouvelles vitesses, une case par emplacement */
    long order_before[MAX_VEHICLES];  /* contrôle V2 (parent) */
    long order_after[MAX_VEHICLES];
    pid_t pid[MAX_VEHICLES];          /* processus de chaque emplacement actif */
    sem_t go[MAX_VEHICLES];           /* parent -> véhicule de l'emplacement s (D25) */
    sem_t done;                       /* véhicules -> parent (D25) */
    pid_t ped_pid[PED_FLOWS];         /* processus des 2n flux piétons (giratoire) */
    sem_t ped_go[PED_FLOWS];          /* parent -> flux */
    int finish;                       /* 1 : les véhicules doivent se terminer */
    int alive;                        /* processus véhicules créés et pas encore attendus */
    long fork_failures;               /* echecs_fork */
} Shared;

/* Crée le segment et les sémaphores. Renvoie NULL après un message perror. */
Shared *proc_create(const Params *params);
/* Crée les processus de la configuration de départ (D30). Renvoie 0, ou -1 si un fork échoue. */
int proc_start(Shared *shared);
/* Pose un véhicule en x (tests) et crée son processus. Renvoie l'emplacement, ou -1. */
int proc_place(Shared *shared, int x, int v);
/* Un pas complet (protocole à deux phases). Renvoie 0, ou -1 (erreur système). */
int proc_step(Shared *shared);

/* Réinitialisation (tâche 12), entre deux pas : tous les fils véhicules et piétons sont arrêtés
   et attendus, puis l'état repart à t = 0 avec shared->params. 0, ou -1. */
int proc_reset(Shared *shared);

/* Fin, en étapes : le consommateur des observations est récupéré entre la fin des véhicules et
   le contrôle V12. */
int proc_stop_vehicles(Shared *shared);
void proc_kill_vehicles(Shared *shared);
int proc_check_no_child(void);
void proc_release(Shared *shared);

/* Enchaînements sans consommateur (tests). */
int proc_destroy(Shared *shared);
void proc_abort(Shared *shared);

#endif /* SE_PROC_H */
