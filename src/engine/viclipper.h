// VIClipper: cuts polygons by planes (srs/VIClipper).
#ifndef VICLIPPER_H
#define VICLIPPER_H

#include "vimath.h"
#include "vicontainers.h"

class VIClipper {
public:
    int Init(int n);
    int Clear();
    int Clip(int count, VIVect3 *in, int numPlanes, VIPlane *planes, int &outCount, VIVect3 **out);

    VIArray<VIVect3> first;     // 0x00
    VIArray<VIVect3> second;    // 0x08
};

#endif
