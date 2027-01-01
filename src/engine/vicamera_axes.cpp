// VICamera: pointing it by a direction or by its three axes.
#include "vimath.h"
#include "vicamera.h"

class VIRaster;

int VICamera::operator()(VIVect3 &at, VIVect3 &newDirection)
{
    VIVect3 x;
    VIVect3 y;
    VIVect3 z;
    CalcAxes(newDirection, x, y, z);
    return Update(at, x, y, z, viewToClip) < 0 ? -1 : 0;
}

int VICamera::operator()(VIVect3 &at, VIVect3 &x, VIVect3 &y, VIVect3 &z)
{
    x.Normalize();
    y.Normalize();
    z.Normalize();
    direction = z;
    return Update(at, x, y, z, viewToClip) < 0 ? -1 : 0;
}

int VICamera::operator()(VIRaster &raster, float newFar)
{
    return Init(raster, location, direction, fov, aspect, nearClip, newFar);
}
