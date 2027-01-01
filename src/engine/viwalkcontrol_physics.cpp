// VIWalkControl::UpdatePhysics: one step of moving and turning.
#include "../ptrint.h"
#include "viwalkcontrol.h"

#define VIMIN(a, b) ((a) <= (b) ? (a) : (b))
#define VIMAX(a, b) ((a) >= (b) ? (a) : (b))

extern "C" {
float powf(float x, float y);
float fmodf(float x, float y);
}

int VIWalkControl::UpdatePhysics(float seconds)
{
    VIVect3 pull;
    VIVect3 turn;

    now.lift = before.lift;
    if (now.lift > 0.0f)
        now.lift = LESSER(GREATER(now.lift - seconds * 6.0f, 0.0f), stepDown);
    else if (now.lift < 0.0f)
        now.lift = LESSER(GREATER(now.lift + seconds * 6.0f, -stepDown), 0.0f);
    float drag;
    if (!((now.state & WALK_UNDER) || (now.state & WALK_SURFACE)))
        drag = powf(now.state & WALK_ONFLOOR ? floorDrag : airDrag, seconds);
    else
        drag = powf(liquidDrag, seconds);
    pull = now.force;
    if (hasGravity) {
        if (!((now.state & WALK_UNDER) || (now.state & WALK_SURFACE)))
            pull += Gravity;
        else if (!(now.state & WALK_SURFACE))
            pull += WGravity;
    }
    float square = seconds * seconds;
    turn = now.turnForce;
    now.location.AddScaled(pull, square * drag);
    now.location.AddScaled(now.speed, seconds * drag);
    now.speed.AddScaled(pull, seconds);
    now.speed *= drag;
    drag = powf(turnDrag, seconds);
    now.angles.AddScaled(turn, square * drag);
    now.angles.AddScaled(now.turnSpeed, seconds * drag);
    now.turnSpeed.AddScaled(turn, seconds);
    now.turnSpeed *= drag;
    if (now.state & WALK_TURNING) {
        float heading = now.targetHeading;
        float difference = heading - now.angles[0];
        if (difference > 3.1415926f)
            heading -= 6.2831853f;
        else if (difference < -3.1415926f)
            heading += 6.2831853f;
        if ((now.turnForce[0] > 0.0f && now.angles[0] > heading) || (now.turnForce[0] < 0.0f && now.angles[0] < heading)) {
            now.angles[0] = now.targetHeading;
            now.turnForce[0] = 0.0f;
            now.turnSpeed[0] = 0.0f;
        }
    }
    now.angles[0] = fmodf(now.angles[0], 6.2831853f);
    if (before.state & WALK_SURFACE)
        now.angles[1] = before.angles[1];
    else if (before.state & WALK_UNDER)
        now.angles[1] = VIMIN(VIMAX(now.angles[1], -1.56079618f), 1.56079618f);
    else if ((now.angles[1] < pitchLow && now.angles[1] < before.angles[1]) || (now.angles[1] > pitchHigh && now.angles[1] > before.angles[1]))
        now.angles[1] = before.angles[1];
    now.angles[2] = 0.0f;
    return 0;
}
