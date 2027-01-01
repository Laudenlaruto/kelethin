// VIPickSegment: a line to pick things with, and the first triangle that it hit.
#ifndef VIPICKSEGMENT_H
#define VIPICKSEGMENT_H

#include "../ptrint.h"
#include "vimath.h"
#include "vicolor.h"

class VIPickSegment {
public:
    VIPickSegment();
    int Init(const VIVect3 &from, const VIVect3 &to);
    int Init(const VIPickSegment &segment, const VIMatrix44 &m);
    int Precalc();
    VIVect3 GetHitPoint();
    VIVect3 GetHitNormal();
    float GetHitTime();
    float GetHitDistance();
    ptrint GetHitMaterial();
    VIColor32F &GetHitColor();

    VIVect3 start;              // 0x00
    VIVect3 end;                // 0x0C
    VIVect3 delta;              // 0x18: end - start
    VIVect3 direction;          // 0x24: delta / length
    float length;               // 0x30
    float inverseLength;        // 0x34
    float hitTime;              // 0x38: how far along, 0 to 1
    ptrint hitMaterial;         // 0x3C: -1 for no hit
    VIVect3 hitNormal;          // 0x40
    VIColor32F hitColor;        // 0x4C
};

#endif
