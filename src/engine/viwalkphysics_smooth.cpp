// srs/VIWalkPhysics: the position with the step smoothing applied.
#include "viwalkcontrol.h"

VIVect3 VIWalkPhysics::GetSmoothLocation() const
{
    VIVect3 p;
    p = location;
    p[1] += lift;
    return VIVect3(p.x, p.y, p.z);
}
