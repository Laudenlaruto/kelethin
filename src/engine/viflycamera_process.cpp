// VIFlyCamera: the camera that flies freely.
#define VIVECT3_CROSS
#include "viscene.h"
#include "viflycamera.h"

extern "C" {
float powf(float base, float exponent);
float fmodf(float number, float divisor);
}

#define PI 3.1415926f
#define DEGREES(n) ((n) * (3.1415926f / 180.0f))
#define STEEPEST (PI / 2.0f - 0.01f)
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

int VIFlyCamera::Init(const VIVect3 &place, const VIVect3 &turn, VICamera &camera, VIScene &scene)
{
    interval = 32;
    longest = 200;
    speeds.x = 45.0f;
    speeds.y = DEGREES(90.0f);
    speeds.z = DEGREES(90.0f);
    drag.x = 0.01f;
    drag.z = 0.01f;
    drag.y = 0.01f;
    unknownF8 = -1;
    last.time = scene.GetTime();
    last.position = place;
    last.angles = turn;
    last.turnSpeed.Set(0.0f, 0.0f, 0.0f);
    last.turnForce.Set(0.0f, 0.0f, 0.0f);
    next = last;
    InitCameraIntermediate();
    SetCamera(camera, scene);
    effect.Reset();
    return 0;
}

int VIFlyCamera::Process(VICamera &camera, VIScene &scene)
{
    long left = scene.GetTime() - last.time;
    effect.Update(left * 0.001f);
    while (left > 0) {
        long step;
        if (longest < left) {
            step = left - longest;
            next.time = last.time + step;
        } else {
            step = interval < left ? interval : left;
            next.time = last.time + step;
            UpdateCameraPhysics(step * 0.001f);
            MoveCamera(scene);
        }
        left -= step;
        last = next;
    }
    ClearCameraForces();
    forward.HPR(next.angles[0], next.angles[1], next.angles[2]);
    up.HPR(next.angles[0], 0.0f, next.angles[2]);
    this->left.Cross(forward, VIVect3(0.0f, 1.0f, 0.0f));
    this->left.Normalize();
    SetCamera(camera, scene);
    return 0;
}

int VIFlyCamera::UpdateCameraPhysics(float seconds)
{
    VIVect3 push;
    VIVect3 turn;
    push = next.force;
    turn = next.turnForce;
    float rest = powf(drag.x, seconds);
    next.position.AddScaled(push, seconds * seconds * rest);
    next.position.AddScaled(next.speed, seconds * rest);
    next.speed.AddScaled(push, seconds);
    next.speed *= rest;
    rest = powf(drag.y, seconds);
    next.angles.AddScaled(turn, seconds * seconds * rest);
    next.angles.AddScaled(next.turnSpeed, seconds * rest);
    next.angles[0] = fmodf(next.angles[0], 2.0f * PI);
    next.angles[1] = MIN(STEEPEST, MAX(-STEEPEST, next.angles[1]));
    next.angles.z = 0.0f;
    next.turnSpeed.AddScaled(turn, seconds);
    next.turnSpeed *= rest;
    return 0;
}
