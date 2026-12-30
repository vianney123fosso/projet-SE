/* Rôle : arbitrage des demandes concurrentes sur une même cellule cible.
 * Décisions : D25, D26, R57, R65.
 * Invariants : un seul gagnant par cellule cible, résultat indépendant de l'ordre des demandes.
 * Fonctions clés : conflit_prime, conflit_arbitrer.
 */
#ifndef SE_CONFLIT_H
#define SE_CONFLIT_H

#include <stdbool.h>

/* Classe d'un véhicule : paramètre fixé à sa création, pas une variable d'état (R31, R51). */
typedef enum { VEH_CLASS_NORMAL = 0, VEH_CLASS_AMBULANCE = 1 } VehicleClass;

typedef struct {
    long vehicle_id;     /* unique */
    int target_cell;     /* < 0 : aucune cellule demandée (sortie), jamais en conflit */
    int progress;        /* position longitudinale à t */
    VehicleClass veh_class;
    bool is_heir;        /* héritier de priorité (R57) */
} ConflitDemande;

/* Vrai si a l'emporte sur b : ambulance, héritier, plus avancé, plus petit id. */
bool conflit_prime(const ConflitDemande *a, const ConflitDemande *b);

/* gagnant[i] = indice de la demande qui obtient la cellule demandée par i (i lui-même si elle
   gagne ou ne demande rien). Renvoie le nombre de perdants. */
int conflit_arbitrer(const ConflitDemande *demandes, int n, int *gagnant);

#endif /* SE_CONFLIT_H */
