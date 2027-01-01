// VIBillboard: what VIRaster::BeginBillboards hands out.
#ifndef VIBILLBOARD_H
#define VIBILLBOARD_H

#include "vimath.h"
#include "vicolor.h"

// A square that faces the camera.
struct VIBillboard {
    VIVect3 position;           // 0x00
    int flags;                  // 0x0C
    float width;                // 0x10
    float height;               // 0x14
    int unknown18[2];
    VIColor32F color;           // 0x20

    void SetColor(const VIColor32F &c) { color = c; }
    void SetColor(float r, float g, float b, float a) { color = VIColor32F(r, g, b, a); }
};

#endif
