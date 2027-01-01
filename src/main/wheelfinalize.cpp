// Wheel::FinalizePosition (unit main/Vehicle), on its own.
#include "vehicle.h"
#include "vec.h"

// Settles the wheel on its suspension and turns it: copies the vehicle's orientation, hangs the wheel off its anchor along its up
// axis, then advances the spin angle.
void Wheel::FinalizePosition()
{
    orient = vehicle->orient;
    Point3 up(orient.m[6], orient.m[7], orient.m[8]);
    int i = index;
    float d = -vehicle->springs[i]->travel * 39.0f * (1.0f - vehicle->wheelLoad[i]) + wheelRadius * 39.0f;
    Point3 scaled(up.x * d, up.y * d, up.z * d);
    Point3 p = vehicle->wheelPos[i] + scaled;
    pos = p;
    objectUpdateInGrid(this);
    if (steer != 0.0f)
        matRot(&orient, 2, (short)(int)(vehicle->steer * (steer / 180.0f) * 32767.0f));
    angle = angle + rpm * 0.0166666667f * 5.9999996f;
    if (angle >= 360.0f)
        angle = angle - 360.0f;
}
