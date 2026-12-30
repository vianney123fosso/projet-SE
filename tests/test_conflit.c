#include "check.h"
#include "config.h"
#include "se/conflit.h"

/* Arbitrage (R57, R65) sur des demandes synthétiques : ambulance > héritier > plus avancé >
   plus petit id, un seul gagnant par cellule, résultat indépendant de l'ordre. */

static void winner_is(const char *name, ConflitDemande a, ConflitDemande b) {
    ConflitDemande both[2] = {a, b}, swapped[2] = {b, a};
    int w[2];
    CHECK(conflit_arbitrer(both, 2, w) == 1 && w[0] == 0 && w[1] == 0, "%s", name);
    CHECK(conflit_arbitrer(swapped, 2, w) == 1 && w[0] == 1 && w[1] == 1, "%s, inversé", name);
}

int main(void) {
    const VehicleClass n = VEH_CLASS_NORMAL, amb = VEH_CLASS_AMBULANCE;

    winner_is("ambulance avant héritier plus avancé", (ConflitDemande){9, 4, 1, amb, false},
              (ConflitDemande){1, 4, 3, n, true});
    winner_is("héritier avant plus avancé", (ConflitDemande){9, 4, 1, n, true},
              (ConflitDemande){1, 4, 3, n, false});
    winner_is("plus avancé avant petit id", (ConflitDemande){9, 4, 3, n, false},
              (ConflitDemande){1, 4, 1, n, false});
    winner_is("plus petit id", (ConflitDemande){1, 4, 2, n, false},
              (ConflitDemande){9, 4, 2, n, false});
    winner_is("deux ambulances : la plus avancée", (ConflitDemande){9, 4, 3, amb, false},
              (ConflitDemande){1, 4, 1, amb, false});

    /* Trois demandes sur une cellule, une seule sur une autre, deux sorties (cible -1). */
    const ConflitDemande d[] = {{1, 7, 0, n, false}, {2, 7, 1, n, false}, {3, 7, 0, n, true},
                                {4, 8, 0, n, false}, {5, -1, 9, n, false}, {6, -1, 9, n, false},
                                {7, MAX_CELLS - 1, 0, n, false}};
    int w[7];
    const int expected[] = {2, 2, 2, 3, 4, 5, 6};
    CHECK(conflit_arbitrer(d, 7, w) == 2, "deux perdants");
    for (int i = 0; i < 7; i++) {
        CHECK(w[i] == expected[i], "demande %d : gagnant %d, attendu %d", i, w[i], expected[i]);
    }
    CHECK(conflit_arbitrer(d, 0, w) == 0, "aucune demande");

    return check_report("test_conflit (arbitrage)");
}
