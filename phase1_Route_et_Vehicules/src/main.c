#include "sim.h"

int main(void) {
    Vehicle car;

    vehicle_init(&car);
    render_road(&car);

    while (car.active) {
        sim_step(&car);
        render_road(&car);
    }

    return 0;
}
