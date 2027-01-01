#ifndef VICOLLRAY_H
#define VICOLLRAY_H

#include "vimath.h"

// A collision ray: segment p0 -> p1, with its direction, length and the result of the last hit test.
class VICollRay {
public:
    VIVect3 p0;       // 0x00 start
    VIVect3 p1;       // 0x0c end
    VIVect3 delta;    // 0x18 p1 - p0
    VIVect3 dir;      // 0x24 delta / length
    float length;     // 0x30
    float invLength;  // 0x34
    VIVect3 origin;   // 0x38 copy of dir, set by Init
    float hitTime;    // 0x44 fraction of the segment (1.0 = no hit)
    int hitIndex;     // 0x48 -1 = no hit
    VIVect3 hitNormal; // 0x4c

    VICollRay();
    int Init(const VICollRay &ray, const VIMatrix44 &m);
    int Init(const VIVect3 &a, const VIVect3 &b);
    int Precalc();
    VIVect3 GetHitPoint();
    VIVect3 &GetHitNormal();
    float GetHitDistance();
    float GetHitTime();
    int Skitter(VIVect3 &v);
};

#endif
