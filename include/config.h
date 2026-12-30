/* Rôle : paramètres déterminants et bornes globales du simulateur.
 * Décisions : D19, D27, D31, D34, D38, D40.
 * Invariants : valeurs uniques partagées entre moteur, SE, observations et visu.
 * Fonctions clés : constantes préprocesseur (aucune fonction).
 */
#ifndef CONFIG_H
#define CONFIG_H

/* Capacité maximale du graphe routier en cellules — borne les topologies (D40). */
#define MAX_CELLS 1024

/* Capacité maximale de la réserve de véhicules (D19, D40). */
#define MAX_VEHICLES 1024

/* Longueur de route par défaut en cellules — option CLI -L. */
#define ROAD_LENGTH_DEFAULT 30

/* Vitesse maximale par défaut en cellules/pas — option CLI -v. */
#define V_MAX_DEFAULT 5

/* Borne supérieure de v_max (un chiffre par case en affichage ASCII) — option CLI -v. */
#define V_MAX_LIMIT 9

/* Capacité du tampon circulaire d'observation (D34) ; -DOBS_SLOTS=1 en build k1. */
#ifndef OBS_SLOTS
#define OBS_SLOTS 64
#endif

/* Nombre maximal d'observations gardées en historique en mode direct dans visu (D33). */
#define OBS_HISTORY_MAX 1000

/* Tranche d'attente sem_timedwait en ms pour détection de panne et bus (D31, D38). */
#define WAIT_SLICE_MS 100

#endif /* CONFIG_H */
