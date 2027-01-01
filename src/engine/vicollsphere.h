// A sphere on its way from p0 to p1.
#ifndef VICOLLSPHERE_H
#define VICOLLSPHERE_H

#include "vicollray.h"

class VICollSphere : public VICollRay {
public:
    VICollSphere();
    int Init(const VICollSphere &sphere, const VIMatrix44 &m);
    int Precalc();
    int Init(VIVect3 &from, VIVect3 &to, float r);

    float radius;               // 0x58
    float invRadius;            // 0x5C
};

#endif
