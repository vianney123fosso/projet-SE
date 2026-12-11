#include "sim.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

void vehicle_init(Vehicle *car) {
    assert(car != NULL);

    car->x = 0;
    car->v = 0;
    car->length = DEFAULT_CAR_LENGTH; /* D12 : longueur initiale d'un véhicule. */
    car->active = true;

    assert(car->length >= 1);
}

void step_accelerate(Vehicle *car) {
    assert(car != NULL);
    assert(car->active);
    assert(car->v >= 0 && car->v <= V_MAX);

    /* D4 étape 1 et D6 : accélération de 1, plafonnée à V_MAX. */
    if (car->v < V_MAX) {
        car->v += 1;
    }

    assert(car->v >= 0 && car->v <= V_MAX);
}

void step_move(Vehicle *car) {
    assert(car != NULL);
    assert(car->active);
    assert(car->x >= 0 && car->x < ROAD_LENGTH);
    assert(car->v >= 0 && car->v <= V_MAX);

    /* D4 étape 4 : déplacement. */
    car->x += car->v;

    /* D9 : route ouverte, le véhicule sort s'il dépasse la dernière cellule. */
    if (car->x >= ROAD_LENGTH) {
        car->active = false;
    }
}

void sim_step(Vehicle *car) {
    assert(car != NULL);
    assert(car->active);

    /* D4 : accélération, décélération, aléa, déplacement. */
    step_accelerate(car);
    /* Étape 2 (décélération de sécurité) : tâche 2. */
    /* Étape 3 (facteur aléatoire) : tâche 3. */
    step_move(car);
}

void render_road(const Vehicle *car) {
    assert(car != NULL);
    assert(ROAD_LENGTH > 0);
    assert(car->length >= 1);

    char road[ROAD_LENGTH + 1];
    memset(road, '.', (size_t)ROAD_LENGTH);
    road[ROAD_LENGTH] = '\0';

    if (car->active) {
        assert(car->x >= 0 && car->x < ROAD_LENGTH);

        for (int k = 0; k < car->length; k++) {
            int pos = car->x - k;
            if (pos >= 0 && pos < ROAD_LENGTH) {
                road[pos] = '#';
            }
        }
    }

    printf("%s\n", road);
}
