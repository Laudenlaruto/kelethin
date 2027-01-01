// Unit main/Vehicle.
#include "vehicle.h"

void Vehicle::SetHold(int v) { hold = v; }

void Wheel::ModifyRPM(float v) { rpm = v; }

void Wheel::Reset()
{
    angle = 0;
    groundRpm = 0;
    rpm = 0;
    inWater = 0;
}

// Spins every wheel up to the speed the ground gives it (scaled by the change of the engine's speed) and, on the driven ones, adds the
// engine's share.
void Vehicle::doDifferential()
{
    float last = rpm;
    float k;
    if (last < 0.0f)
        rpm = 0.0f;
    if (last != 0.0f)
        k = rpm / last;
    else
        k = 1.0f;
    for (int i = 0; i < wheelCount; i++) {
        wheels[i]->SetNaturalRPM();
        wheels[i]->ModifyRPM(wheels[i]->rpm * k);
        if (wheels[i]->driven != 0) {
            float v = rpm / (spec->ratio / gearRatio);
            if (reverse != 0)
                v = -v;
            else if (v < 0.0f)
                v = 0.0f;
            wheels[i]->ModifyRPM(v * (1.0f - brake));
        }
    }
}

// Finds the seat `key` sits in (past the last one when it isn't seated), places it, and gives the heading the rider faces:
// the vehicle's own forward, turned by the rider's angle.
void Vehicle::GetPlayerPosition(int key, Point3 *pos, short *heading)
{
    int i = 0;
    if (seatCount > 0) {
        for (i = 0; i < seatCount; i++) {
            if (seatKey[i] == key)
                break;
        }
    }
    getSeatPosition(i, pos);
    Rider *r = riders[i];
    if (r) {
        Matrix33 m = orient;
        matRot(&m, 2, (short)(int)(r->yaw * 0.0055555553f * 32767.0f));
        *heading = iatan2(-m.m[4], -m.m[3]);
    } else {
        *heading = iatan2(-orient.m[4], -orient.m[3]);
    }
}

// Draws the wheel turned by its rotation, mirrored when it sits on the left side of the vehicle.
void Wheel::msg_draw()
{
    Matrix34 m;
    if (vehicle->wheelOffset[index].x > 0.0f) {
        m.m[0] = orient.m[0];
        m.m[1] = orient.m[1];
        m.m[2] = orient.m[2];
    } else {
        m.m[0] = -orient.m[0];
        m.m[1] = -orient.m[1];
        m.m[2] = -orient.m[2];
    }
    m.m[3] = orient.m[3];
    m.m[4] = orient.m[4];
    m.m[5] = orient.m[5];
    m.m[6] = orient.m[6];
    m.m[7] = orient.m[7];
    m.m[8] = orient.m[8];
    m.m[9] = pos.x;
    m.m[10] = pos.y;
    m.m[11] = pos.z;
    matRot(&m, 0, (short)(int)(angle * 0.0055555553f * 32767.0f));
    modelDraw(model, texture, 1, pos, &m, 0, drawFlags, 0, 0);
    modelResetOptionalParams();
}

// While its slot of the vehicle carries weight, the rpm it would spin at if rolling freely along the ground: the speed along
// the wheel's axis over its radius, in turns per minute.
void Wheel::SetNaturalRPM()
{
    int i = index;
    Vehicle *v = vehicle;
    if (v->wheelLoad[i] != 0.0f) {
        Point3 *a = &v->wheelAxis[i];
        Point3 *b = &v->wheelVelocity[i];
        float r = (a->x * b->x + a->y * b->y + a->z * b->z) / circumference * 60.0f;
        groundRpm = r;
        rpm = r;
    }
}

// Clears the forces and torques gathered for this step.
void Vehicle::startForces()
{
    torqueAcc.x = torqueAcc.y = torqueAcc.z = forceAcc.x = forceAcc.y = forceAcc.z = 0.0f;
}
