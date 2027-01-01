// What the decoder of an animation's motion and its users share (animupdate.cpp, animadvancetime.cpp, evaluateanimation.cpp).
#ifndef ANIMMOTION_H
#define ANIMMOTION_H

#define ANIMFRAME_MOTION
#define QUAT_CTOR
#include "math3d.h"
#include "vec.h"
#include "body.h"           // Quat
#include "animationstate.h"

short iatan2(float s, float c);

inline Quat operator*(const Quat &a, float s) { return Quat(a.w * s, a.x * s, a.y * s, a.z * s); }
inline Quat operator+(const Quat &a, const Quat &b) { return Quat(a.w + b.w, a.x + b.x, a.y + b.y, a.z + b.z); }
inline Quat &operator+=(Quat &a, const Quat &b)
{
    a.w += b.w;
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
    return a;
}

// The turn about the vertical axis of a rotation.
static inline int yawOf(Quat *q)
{
    float x = q->x;
    float y = q->y;
    float z = q->z;
    float w = q->w;
    return iatan2(2.0f * (x * y + z * w), x * x - y * y - z * z + w * w);
}

#endif
