// VIScene::RasterUISprite.
#include "viscene.h"

class VICamera;
class VIScene;

int VIScene::RasterUISprite(VICamera &camera, int id, unsigned int color)
{
    int zone = lighting;

    lighting = -1;
    if (!raster)
        return -1;
    if (sprites[id]->Raster(camera, *this, *raster, color) < 0)
        return -1;
    lighting = zone;
    return 0;
}
