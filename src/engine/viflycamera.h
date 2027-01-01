// VIFlyCamera: the camera that flies freely.
#ifndef VIFLYCAMERA_H
#define VIFLYCAMERA_H

#include "vimath.h"
#include "vicameraeffect.h"

class VICamera;
class VIScene;

// Where the camera is and how it moves. The next one is worked out from the last one.
struct VIFlyCameraState {
    long time;                  // 0x00
    VIVect3 position;           // 0x08
    VIVect3 angles;             // 0x14
    VIVect3 speed;              // 0x20
    VIVect3 turnSpeed;          // 0x2C
    VIVect3 force;              // 0x38
    VIVect3 turnForce;          // 0x44
};

class VIFlyCamera {
public:
    int Init(VICamera &camera, VIScene &scene);
    int Init(const VIVect3 &position, const VIVect3 &angles, VICamera &camera, VIScene &scene);
    int Process(VICamera &camera, VIScene &scene);
    int UpdateCameraPhysics(float seconds);
    int TurnLeft(float amount);
    int PitchDown(float amount);
    int Forward(float forward, float left);
    int Hover(float up, float left, float vertical);
    int SetCamera(VICamera &camera, VIScene &scene);
    int InitCameraIntermediate();
    int MoveCamera(VIScene &scene);
    int FreeLook(float yaw, float pitch);
    int ClearCameraForces();

    VIVect3 forward;            // 0x00
    VIVect3 up;                 // 0x0C
    VIVect3 left;               // 0x18
    VIFlyCameraState next;      // 0x28
    float moveSpeed;            // 0x78
    float yawSpeed;             // 0x7C
    float pitchSpeed;           // 0x80
    VIFlyCameraState last;      // 0x88
    int interval;               // 0xD8: milliseconds
    int longest;                // 0xDC
    VIVect3 speeds;             // 0xE0: a second
    VIVect3 drag;               // 0xEC: what is left of a speed after a second
    int unknownF8;              // 0xF8
    VICameraEffect effect;      // 0xFC
};

#endif
