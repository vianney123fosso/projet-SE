/* Rôle : arbitrage d'une cellule cible disputée.
 * Décisions : D25, D26, R57, R65.
 * Invariants : un seul gagnant par cellule cible, déterminisme (id uniques).
 * Fonctions clés : conflit_prime, conflit_arbitrer.
 */
#include "se/conflit.h"
#include "config.h"
#include <assert.h>
#include <stddef.h>

bool conflit_prime(const ConflitDemande *a, const ConflitDemande *b) {
    assert(a != NULL && b != NULL && a->vehicle_id != b->vehicle_id);
    if (a->veh_class != b->veh_class) {
        return a->veh_class == VEH_CLASS_AMBULANCE;
    }
    if (a->is_heir != b->is_heir) {
        return a->is_heir;
    }
    if (a->progress != b->progress) {
        return a->progress > b->progress;
    }
    return a->vehicle_id < b->vehicle_id;
}

/* [CODE CRITIQUE SE : Arbitrage de cellule cible — D25, D26, R57, R65]
 * Problème : après la phase de calcul, deux véhicules de voies différentes peuvent demander la
 *   même cellule ; la laisser aux processus créerait une course critique.
 * Mécanisme : entre les deux phases de la barrière, le parent seul lit toutes les demandes et
 *   désigne un gagnant par cellule selon un ordre total. Aucun verrou par cellule.
 * Invariant garanti : un seul gagnant par cellule cible ; même résultat quel que soit l'ordre
 *   des demandes, donc sim et sim_proc identiques (D28).
 * Paramètre clé : MAX_CELLS (voir include/config.h)
 */
int conflit_arbitrer(const ConflitDemande *demandes, int n, int *gagnant) {
    assert(demandes != NULL && gagnant != NULL && n >= 0);

    int meilleur[MAX_CELLS]; /* indice + 1 de la meilleure demande par cellule, 0 : aucune */
    for (int c = 0; c < MAX_CELLS; c++) {
        meilleur[c] = 0;
    }
    for (int i = 0; i < n; i++) {
        int c = demandes[i].target_cell;
        assert(c < MAX_CELLS);
        if (c >= 0 && (meilleur[c] == 0 || conflit_prime(&demandes[i], &demandes[meilleur[c] - 1]))) {
            meilleur[c] = i + 1;
        }
    }
    int perdants = 0;
    for (int i = 0; i < n; i++) {
        int c = demandes[i].target_cell;
        gagnant[i] = c < 0 ? i : meilleur[c] - 1;
        perdants += gagnant[i] != i;
    }
    return perdants;
}
