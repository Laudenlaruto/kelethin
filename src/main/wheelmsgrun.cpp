// Wheel::msg_run (unit main/Vehicle), on its own.
#pragma implementation "vehicle.h"    // the type info of Wheel comes out here
#include "vehicle.h"

extern _worldHeader *world;

// Stirs the water under the wheel: more ripples the faster it turns, a lazy one now and then when it is still.
void Wheel::msg_run()
{
    f15C = vehicle->f180;
    Point3 at;
    at.x = pos.x;
    at.y = pos.y;
    at.z = pos.z - wheelRadius * 39.0f;
    inWater = worldCheckForWater(world, at, 24.0f, 0);
    if (inWater) {
        Point3 *v = &vehicle->wheelVelocity[index];
        int speed = (int)sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
        if (speed <= 0) {
            if (eRand() % 20 == 0)
                worldPerturbWater(world, at, 400.0f, 24.0f);
        } else if ((unsigned short)(eRand() & 1) && (int)eRand() % speed != 0) {
            worldPerturbWater(world, at, (float)(speed * 100), 24.0f);
        }
    }
}
