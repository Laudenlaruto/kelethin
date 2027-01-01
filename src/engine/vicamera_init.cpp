// VICamera::Init.
#define VIMATRIX44_CTOR
#include "vimath.h"
#include "viraster_class.h"
#include "vicamera.h"

extern "C" float tanf(float angle);

#define PI 3.14159265f

int VICamera::Init(VIRaster &raster, const VIVect3 &at, const VIVect3 &direction, float newFov, float newAspect, float newNear, float newFar)
{
    VIMatrix44 projection;
    VIVect3 x;
    VIVect3 y;
    VIVect3 z;
    float slope = tanf(newFov * (PI / 180.0f) * 0.5f);
    float bottom = slope * newNear;
    float top = -slope * newNear;
    raster.Frustum(projection, top * newAspect, bottom * newAspect, bottom, top, newNear, newFar);
    nearClip = newNear;
    farClip = newFar;
    fov = newFov;
    aspect = newAspect;
    CalcAxes(direction, x, y, z);
    if (Update(at, x, y, z, projection) < 0)
        return -1;
    return 0;
}
