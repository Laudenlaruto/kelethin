// VIScene::RasterSprite.
#include "viscene.h"

class VICamera;
class VIScene;

int VIScene::RasterSprite(VICamera &camera, int id, unsigned int color)
{
    if (!raster) {
        return -1;
    }
    return sprites[id]->Raster(camera, *this, *raster, color);
}
