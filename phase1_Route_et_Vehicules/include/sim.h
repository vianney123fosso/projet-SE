#ifndef SIM_H
#define SIM_H

#include <stdbool.h>

/* Paramètres provisoires de la tâche 1 (SPEC.md §2 et §4). */
#define ROAD_LENGTH 50
#define V_MAX 5
#define DEFAULT_CAR_LENGTH 1

typedef struct {
    int x;
    int v;
    int length;
    bool active;
} Vehicle;

void vehicle_init(Vehicle *car);
void step_accelerate(Vehicle *car);
void step_move(Vehicle *car);
void sim_step(Vehicle *car);
void render_road(const Vehicle *car);

#endif /* SIM_H */
