#include "modele/alea.h"
#include "check.h"

/* D27 : valeur de contrôle de la spec, tirage dans [0, 1), absence d'état. */
int main(void) {
    double u = tirage(1, 1, 0);
    CHECK(u == 0.28224809303269816, "tirage(1, 1, 0) = %.17g, attendu 0.28224809303269816", u);

    double first = tirage(7, 3, 11);
    for (uint64_t t = 0; t < 1000; t++) {
        double w = tirage(1, 5, t);
        CHECK(w >= 0.0 && w < 1.0, "tirage(1, 5, %llu) = %.17g hors de [0, 1)",
              (unsigned long long)t, w);
    }
    CHECK(tirage(7, 3, 11) == first, "tirage(7, 3, 11) a changé après d'autres appels");

    return check_report("test_tirage (D27)");
}
