#ifndef CHECK_H
#define CHECK_H

#include <stdio.h>

/* Compte les échecs sans arrêter le test, pour voir tous les écarts d'un coup. */
static int check_failures = 0;

#define CHECK(cond, ...)                                       \
    do {                                                       \
        if (!(cond)) {                                         \
            check_failures++;                                  \
            printf("  ÉCHEC %s:%d : ", __FILE__, __LINE__);    \
            printf(__VA_ARGS__);                               \
            printf("\n");                                      \
        }                                                      \
    } while (0)

static int check_report(const char *name) {
    printf("%s : %s\n", name, check_failures == 0 ? "OK" : "ÉCHEC");
    return check_failures == 0 ? 0 : 1;
}

#endif /* CHECK_H */
