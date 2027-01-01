// VIWalkControl: its numbers, a step, and what the sprite is to do.
#include "viwalkcontrol.h"
#include "vicsprite.h"

extern "C" float powf(float x, float y);

// The angle in degrees.
#define DEGREES(n) ((n) * (3.1415926f / 180.0f))

class VIScene;

int VIWalkControl::InitParms()
{
    interval = 32;
    longest = 200;
    moves = 0.5f;
    walkSpeed = 3.0f;
    runSpeed = 8.83333f;
    f014 = 4.416665f;
    turnSpeed = DEGREES(90.0f);
    pitchSpeed = DEGREES(45.0f);
    swimSpeed = 3.0f;
    stepUp = 0.3f;
    stepDown = 0.6f;
    f02C = DEGREES(60.0f);
    clearance = 1.8f;
    height = 1.2f;
    radius = 0.6f;
    floorRadius = 0.001f;
    floorDrag = 0.02f;
    airDrag = 0.8f;
    liquidDrag = 0.02f;
    turnDrag = 0.01f;
    pitchDrag = 0.01f;
    probe = 0.1f;
    walkFrom = 0.01f;
    runFrom = 0.7f;
    hasGravity = 1;
    sceneMask = -1;
    pitchLow = -1.5607962f;         // a little less than 90 degrees
    pitchHigh = 1.5607962f;
    pitchRate = DEGREES(30.0f);
    return 0;
}

int VIWalkControl::InitIntermediate()
{
    float seconds = interval * 0.001f;
    float walk = powf(floorDrag, seconds);
    powf(airDrag, seconds);
    float turn = powf(turnDrag, seconds);
    float climb = powf(liquidDrag, seconds);
    float swim = powf(pitchDrag, seconds);
    walkForce = (walkSpeed - walkSpeed * walk) / (walk * seconds);
    runForce = (runSpeed - runSpeed * walk) / (walk * seconds);
    turnPower = (turnSpeed - turnSpeed * turn) / (turn * seconds);
    swimForce = (swimSpeed - swimSpeed * climb) / (climb * seconds);
    pitchPower = (pitchSpeed - pitchSpeed * swim) / (swim * seconds);
    UpdateDirections();
    flags = 0;
    return 0;
}
