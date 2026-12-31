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

/* Vitesse maximale par défaut en cellules/pas — option CLI -m. */
#define V_MAX_DEFAULT 5

/* Paramètres de référence du rapport (R77). Ceux du giratoire et des piétons ne sont pas encore
   utilisés. En route à une voie (-k 1), les défauts de la tâche 6 (p = 0) sont conservés ;
   P_BRAKE_DEFAULT et GAMMA_AMB_DEFAULT sont les défauts de -k 2. */
#define DX_METERS 7.5
#define DT_SECONDS 1.0
#define RING_BRANCHES_DEFAULT 4
#define RING_CELLS_DEFAULT 40
#define BRANCH_LEN_IN 20
#define BRANCH_LEN_OUT 20
#define CROSSWALK_DELTA 1
#define P_BRAKE_DEFAULT 0.2
#define GAMMA_AMB_DEFAULT 0.02
#define PED_WAVE_STEPS 3
#define PED_QUEUE_MAX 20
#define PED_QUOTA_MP 5
#define ENTRY_TOKEN_ME 10
#define INNER_LANE_LMAX 1
#define TOL_HORIZON_H 3
#define MEASURE_WARMUP_STEPS 500
#define MEASURE_STEPS 5000
#define MEASURE_SEEDS 30

/* Giratoire (tâche 8, R18 à R25, R60, R77) : n = RING_BRANCHES_DEFAULT, N = RING_CELLS_DEFAULT
   cellules par voie d'anneau, branches de BRANCH_LEN_IN et BRANCH_LEN_OUT cellules. */
#define GIR_BRANCHES RING_BRANCHES_DEFAULT
#define GIR_RING RING_CELLS_DEFAULT
#define GIR_S (GIR_RING / GIR_BRANCHES)
#define GIR_FILES (2 * GIR_BRANCHES)   /* files d'entrée : 2 par branche (R49) */
#define GIR_CELLS (2 * GIR_RING + GIR_FILES * (BRANCH_LEN_IN + BRANCH_LEN_OUT))
/* Borne de -q au giratoire : chaque file garde les destinations de ses véhicules en attente. */
#define GIR_QUEUE_MAX 64

/* Piétons et politiques (tâche 10) : 2n flux (R61). Les autres valeurs sont celles de R77
   (PED_WAVE_STEPS par moitié, PED_QUEUE_MAX, PED_QUOTA_MP, ENTRY_TOKEN_ME, INNER_LANE_LMAX,
   TOL_HORIZON_H). TOL_EPSILON_DEFAULT est PROVISOIRE : R77 ne fixe pas epsilon. */
#define PED_FLOWS (2 * GIR_BRANCHES)
#define TOL_EPSILON_DEFAULT 0.01
#define PED_QUEUE_LIMIT 1000       /* borne de --q-p */
#define PED_STEPS_LIMIT 100        /* borne de --tau-p et --horizon */

/* Nombre de pas à l'arrêt à partir duquel un véhicule est dit en famine (tâche 11). */
#define FAMINE_WAIT_STEPS 10

/* Commandes en direct (tâche 9) : borne de Q_max hors giratoire, et avance maximale du parent sur
   l'affichage en mode continu (-T 0), pour qu'un réglage se voie aussitôt. */
#define CMD_QMAX_MAX 1000
#define LIVE_LEAD 2

/* Nombre maximal de voies de la route droite — option CLI -k. */
#define MAX_LANES 2

/* Rayon de cession devant une ambulance, r = v_max (R50, R57). */
#define YIELD_RADIUS(v_max) (v_max)

/* Borne supérieure de v_max (un chiffre par case en affichage ASCII) — option CLI -m. */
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
