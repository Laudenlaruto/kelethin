// srs/VIFlyCamera: turning, moving, and handing the position over to the camera.
#define VIVECT3_COPY
#include "../ptrint.h"
#include "vicamera.h"
#include "viflycamera.h"

extern "C" float powf(float x, float y);

int VIFlyCamera::Init(VICamera &camera, VIScene &scene)
{
    VIVect3 cameraPosition;
    VIVect3 direction;
    VIVect3 cameraAngles;
    cameraPosition = camera.location;
    direction = camera.direction;
    direction.HPR(&cameraAngles.x, &cameraAngles.y, &cameraAngles.z);
    return Init(cameraPosition, cameraAngles, camera, scene);
}

int VIFlyCamera::TurnLeft(float amount)
{
    VIVect3 delta;
    VIVect3 axis;
    amount = GREATER(amount, -1.0f);
    amount = LESSER(amount, 1.0f);
    axis.Set(1.0f, 0.0f, 0.0f);
    delta.AddScaled(axis, yawSpeed);
    next.turnForce.AddScaled(delta, amount);
    return 0;
}

int VIFlyCamera::PitchDown(float amount)
{
    VIVect3 delta;
    VIVect3 axis;
    amount = GREATER(amount, -1.0f);
    amount = LESSER(amount, 1.0f);
    axis.Set(0.0f, 1.0f, 0.0f);
    delta.AddScaled(axis, pitchSpeed);
    next.turnForce.AddScaled(delta, amount);
    return 0;
}

int VIFlyCamera::Forward(float forwardAmount, float leftAmount)
{
    forwardAmount = GREATER(forwardAmount, -1.0f);
    forwardAmount = LESSER(forwardAmount, 1.0f);
    leftAmount = GREATER(leftAmount, -1.0f);
    leftAmount = LESSER(leftAmount, 1.0f);
    VIVect3 amounts;
    amounts[0] = forwardAmount;
    amounts[1] = leftAmount;
    amounts[2] = 0.0f;
    amounts.Magnitude();        // not used
    amounts.Normalize();
    next.force.AddScaled(forward, moveSpeed * amounts[0]);
    next.force.AddScaled(left, moveSpeed * amounts[1]);
    return 0;
}

int VIFlyCamera::Hover(float upAmount, float leftAmount, float verticalAmount)
{
    upAmount = GREATER(upAmount, -1.0f);
    upAmount = LESSER(upAmount, 1.0f);
    leftAmount = GREATER(leftAmount, -1.0f);
    leftAmount = LESSER(leftAmount, 1.0f);
    verticalAmount = GREATER(verticalAmount, -1.0f);
    verticalAmount = LESSER(verticalAmount, 1.0f);
    VIVect3 amounts;
    amounts[0] = upAmount;
    amounts[1] = leftAmount;
    amounts[2] = verticalAmount;
    amounts.Magnitude();        // not used
    amounts.Normalize();
    next.force.AddScaled(up, moveSpeed * amounts[0]);
    next.force.AddScaled(left, moveSpeed * amounts[1]);
    VIVect3 vertical(0.0f, 1.0f, 0.0f);
    next.force.AddScaled(vertical, moveSpeed * amounts[2]);
    return 0;
}

int VIFlyCamera::InitCameraIntermediate()
{
    float seconds = interval * 0.001f;
    float x = powf(drag.x, seconds);
    float y = powf(drag.y, seconds);
    float z = powf(drag.z, seconds);
    moveSpeed = (speeds.x - speeds.x * x) / (x * seconds);
    yawSpeed = (speeds.y - speeds.y * y) / (y * seconds);
    pitchSpeed = (speeds.z - speeds.z * z) / (z * seconds);
    forward.HPR(next.angles[0], next.angles[1], next.angles[2]);
    up.HPR(next.angles[0], 0.0f, next.angles[2]);
    VIVect3 &side = left;
    VIVect3 vertical(0.0f, 1.0f, 0.0f);
    side.x = -forward.z;
    side.y = 0.0f;
    side.z = forward.x;
    left.Normalize();
    return 0;
}

int VIFlyCamera::SetCamera(VICamera &camera, VIScene &scene)
{
    VIVect3 at;
    VIVect3 direction;
    at = next.position;
    direction.HPR(next.angles.x, next.angles.y, 0.0f);
    VIVect3 shownAt(at);
    VIVect3 shownDirection(direction);
    effect.Apply(shownAt, shownDirection);
    camera(shownAt, shownDirection);
    return 0;
}
