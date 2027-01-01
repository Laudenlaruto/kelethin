// A rigid body, by itself, for the classes that hold one. The functions are in body.h.
#ifndef BODYSTRUCT_H
#define BODYSTRUCT_H

#include "point.h"
#include "matrixstruct.h"

struct Quat {
    float x, y, z, w;
#ifdef QUAT_CTOR                         // animupdate.cpp
    Quat() {}
    Quat(float aw, float ax, float ay, float az) { w = aw; x = ax; y = ay; z = az; }
#endif
};

// Offsets known so far.
struct _body {
    float invMass;              // 0x00
    float invInertia[3];        // 0x04: diagonal inverse inertia, body space
    Point3 pos;                 // 0x10
    Quat quat;                  // 0x1C
    Point3 vel;                 // 0x2C
    Point3 angMom;              // 0x38
    Matrix33 orient;            // 0x44: from the quaternion at 0x1C
    Matrix33 rot;               // 0x68
    Point3 angVel;              // 0x8C
};

#endif
