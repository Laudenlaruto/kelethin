// Vehicle::addWheel (unit main/Vehicle), on its own.
// NONMATCHING draft, 89/91 aligned, same size: retail forms the wheels[] slot address as (this + 0xC) + (4 * count + 0x410)
// where we fold it to this + (4 * count) + 0x41C; only those two instructions differ.
#include "vehicle.h"

// Puts a new wheel in the next slot (replacing whatever was there), then recounts the driven wheels.
void Vehicle::addWheel(char *name, int driven, float steer, float x, float y, float z)
{
    delete wheels[wheelCount];
    wheelOffset[wheelCount].x = x;
    wheelOffset[wheelCount].y = y;
    wheelOffset[wheelCount].z = z;
#ifdef FAYDARK_PC              // the old compiler takes the place in the table before it counts
    int slot = wheelCount++;
    wheels[slot] = new (blockAlloc(sizeof(Wheel))) Wheel(name, driven, steer, this, slot);
#else
    wheels[wheelCount] = new (blockAlloc(sizeof(Wheel))) Wheel(name, driven, steer, this, wheelCount++);
#endif
    drivenWheels = 0;
    for (int i = 0; i < wheelCount; i++)
        if (wheels[i]->driven)
            drivenWheels += 1.0f;
}
