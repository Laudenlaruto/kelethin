// VIPointSprite: Init.
#include "visprite.h"

int VIPointSprite::Init(VIPointType newType)
{
    pointType = newType;
    sphere.r = 0.1f;
    sphere.c.Set(0.0f, 0.0f, 0.0f);
    const VISphere &s = sphere;
    VIVect3 &min = bounds.min;
    min = s.c;
    {
        float r = s.r;
        min.x -= r;
        min.y -= r;
        min.z -= r;
    }
    VIVect3 &max = bounds.max;
    max = s.c;
    {
        float r = s.r;
        max.x += r;
        max.y += r;
        max.z += r;
    }
    return 0;
}
