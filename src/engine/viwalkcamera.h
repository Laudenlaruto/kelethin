// VIWalkCamera: the camera that goes round the one it follows (srs/VIWalkCamera).
#ifndef VIWALKCAMERA_H
#define VIWALKCAMERA_H

#include "viwalkcontrol.h"
#include "vicameraeffect.h"

class VICamera;

enum VIWalkCameraMode { VIWALKCAMERA_0, VIWALKCAMERA_1, VIWALKCAMERA_2, VIWALKCAMERA_3 };

// Where the camera is and how it moves. The next one is worked out from the last one.
struct VIWalkCameraState {
    long time;                  // 0x00
    int flags;                  // 0x08: 1: it turns, 2: no way, 4: too near, 8: it pitches
    VIVect3 orbit;              // 0x0C: the angles round the one it follows
    VIVect3 orbitSpeed;         // 0x18
    VIVect3 orbitForce;         // 0x24
    float distance;             // 0x30
    float distanceSpeed;        // 0x34
    float distanceForce;        // 0x38
    VIVect3 location;           // 0x3C
    float newAngle;             // 0x48
    float newPitch;             // 0x4C
};

class VIWalkCamera : public VIWalkControl {
public:
    int Init(VICamera &camera, VIScene &scene);
    int Init(const VIVect3 &place, const VIVect3 &turn, VICamera &camera, VIScene &scene);
    int SetLocation(const VIVect3 &place, const VIVect3 &turn, VICamera &camera, VIScene &scene);
    int Process(VICamera &camera, VIScene &scene, int farPlane);
    int UpdateCameraPhysics(float seconds);
    int MoveCamera(VIScene &scene);
    int Halt();
    int SetCamera(VICamera &camera, VIScene &scene, int farPlane);
    int InitCameraIntermediate(VIScene &scene);
    int FindOrbitAngle(float angle, VIScene &scene, float &found);
    int FindBestOrbitAngle(float angle, VIScene &scene, float &found);
    int ChooseOrbitAngle(float angle, VIScene &scene);
    int SetCameraMode(VIWalkCameraMode newMode);
    int SetOrbitAngle(float angle);
    int SetOrbitAngleBehind();
    int SetOrbitPitchAngle(float angle);
    int SetDefOrbitPitchAngle(float angle);
    int SetOrbitDistance(float distance);
    int OrbitRight(float amount);
    int OrbitIn(float amount);
    int ClearCameraForces();

    VIWalkCameraState next;     // 0x1A0
    float orbitPower;           // 0x1F0
    float distancePower;        // 0x1F4
    VIWalkCameraState last;     // 0x1F8
    int collides;               // 0x248
    float height0;              // 0x24C: over the place, in mode 0
    float orbitRate;            // 0x250
    float distanceRate;         // 0x254
    float orbitDrag;            // 0x258
    float distanceDrag;         // 0x25C
    float nearestDistance;      // 0x260
    float farthestDistance;     // 0x264
    float orbitPitch;           // 0x268
    float highPitch;            // 0x26C
    float cameraRadius;         // 0x270
    float eyeHeight;            // 0x274
    float lookHeight;           // 0x278
    VIWalkCameraMode mode;      // 0x27C
    float turnRate;             // 0x280
    float zoomRate;             // 0x284
    float nearest;              // 0x288
    VICameraEffect effect;      // 0x28C
};

#endif
