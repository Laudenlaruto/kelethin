// VIPointLight: Init.
#include "visprite.h"

int VIPointLight::Init(float radius, const VIColor32F &newColor)
{
    sphere.r = radius;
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
    color = newColor;
    return 0;
}
