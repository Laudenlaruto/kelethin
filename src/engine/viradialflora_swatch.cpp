// VIRadialFloraSystem init and swatch release.
#include "viscene.h"

int VIRadialFloraSystem::Init(VIScene &scene)
{
    if (Clear() < 0)
        return -1;
    this->scene = &scene;
    raster = scene.raster;
    collide = scene.collide;
    return 0;
}

int VIRadialFloraSystem::ReleaseSwatch(int i)
{
    delete swatches[i];
    swatches[i] = 0;
    return 0;
}
