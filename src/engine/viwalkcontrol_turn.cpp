// srs/VIWalkControl: turning and pitching.
#define VIVECT3_CROSS
#include "../ptrint.h"
#include "viwalkcontrol.h"

#define VIMIN(a, b) ((b) < (a) ? (b) : (a))
#define VIMAX(a, b) ((a) < (b) ? (b) : (a))

int VIWalkControl::SetPitchRange(float low, float high)
{
    pitchLow = LESSER(GREATER(low, -1.56079618f), 1.56079618f);
    pitchHigh = LESSER(GREATER(high, -1.56079618f), 1.56079618f);
    now.angles[1] = VIMIN(VIMAX(now.angles[1], pitchLow), pitchHigh);
    before.angles[1] = VIMIN(VIMAX(before.angles[1], pitchLow), pitchHigh);
    return 0;
}

int VIWalkControl::AutoPitch(float seconds)
{
    float target;
    if (now.state & 0x10A8)
        target = -0.08726646f;
    else if (now.state & 0x854)
        target = now.angles[1];
    else
        target = VIMIN(VIMAX(now.angles[1], pitchLow), pitchHigh);
    float difference = target - now.angles[1];
    float step = pitchRate * seconds;
    if (difference >= 0.0f) {
        if (difference <= step)
            now.angles[1] = target;
        else
            now.angles[1] = before.angles[1] + step;
    } else {
        if (step <= difference)
            now.angles[1] = target;
        else
            now.angles[1] = before.angles[1] - step;
    }
    return 0;
}

// The short way round.
int VIWalkControl::SetTargetHeading(float heading)
{
    now.targetHeading = heading;
    float difference = heading - now.angles[0];
    if (difference > 3.1415926f)
        heading -= 6.2831853f;
    else if (difference < -3.1415926f)
        heading += 6.2831853f;
    if (now.angles[0] < heading)
        TurnLeft(1.0f);
    if (now.angles[0] > heading)
        TurnLeft(-1.0f);
    return 0;
}

int VIWalkControl::TurnLeft(float amount)
{
    VIVect3 delta;
    VIVect3 axis;
    amount = GREATER(amount, -1.0f);
    amount = LESSER(amount, 1.0f);
    axis.Set(1.0f, 0.0f, 0.0f);
    delta.AddScaled(axis, turnPower);
    now.turnForce.AddScaled(delta, amount);
    return 0;
}

// In a liquid it is swimming up.
int VIWalkControl::PitchDown(float amount)
{
    VIVect3 delta;
    VIVect3 axis;
    if (!(before.state & 0x10A8)) {
        amount = GREATER(amount, -1.0f);
        amount = LESSER(amount, 1.0f);
        axis.Set(0.0f, 1.0f, 0.0f);
        delta.AddScaled(axis, pitchPower);
        now.turnForce.AddScaled(delta, amount);
    } else {
        amount = GREATER(amount, 0.0f);
        amount = LESSER(amount, 1.0f);
        axis.Set(0.0f, -1.0f, 0.0f);
        delta.AddScaled(axis, swimForce);
        now.force.AddScaled(delta, amount);
    }
    return 0;
}

int VIWalkControl::SwimUp(float amount)
{
    if ((now.state & 0x10A8) || (now.state & 0x854)) {
        amount = GREATER(amount, -1.0f);
        amount = LESSER(amount, 1.0f);
        now.force.AddScaled(VIVect3(0.0f, 1.0f, 0.0f), swimForce * amount);
    }
    return 0;
}

int VIWalkControl::UpdateDirections()
{
    forward.HPR(now.angles[0], 0.0f, now.angles[2]);
    look.HPR(now.angles[0], now.angles[1], now.angles[2]);
    VIVect3 vertical;
    vertical.Set(0.0f, 1.0f, 0.0f);
    side.Cross(forward, vertical);
    side.Normalize();
    up.Cross(look, side);
    return 0;
}
