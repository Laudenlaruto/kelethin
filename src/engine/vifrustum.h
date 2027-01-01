// Snowblind engine view frustum: its 8 corners and the 6 face planes built from them.
#ifndef VIFRUSTUM_H
#define VIFRUSTUM_H

#include "vimath.h"

class VIFrustum {
public:
    VIVect3 vertex[8];  // 0x00
    VIPlane plane[6];   // 0x60

    int CalcPlanes();
    int Cull(const VIBBox &b, const VIMatrix44 &m) const;
    int Init();
    int Cull(const VIVect3 &p, float r) const;
    int Cull(const VISphere &s) const;
    const VIPlane &Plane(int i) const;
    void SetPlane(int i, const VIPlane &p);
    const VIVect3 &Vertex(int i) const;
    void SetVertex(int i, const VIVect3 &v);
};

#endif
