// VICamera::operator().

#include "vicamera.h"

class VIRaster;
class VIVect3;

int VICamera::operator()(VIRaster &raster, VIVect3 &at, VIVect3 &direction, float newFar)
{
    return Init(raster, at, direction, fov, aspect, nearClip, newFar);
}
