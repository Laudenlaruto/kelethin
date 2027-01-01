// VIPointLight and VIPointSprite: Copy.
#include "viscene.h"

class VIRaster;
class VISoundDevice;
class VICollide;
class VISprite;

int VIPointSprite::Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold)
{
    int index = scene.CreateSprite(type, hold);
    if (index < 0)
        return -1;
    VIPointSprite *copy = (VIPointSprite *)scene.Sprite(index);
    copy->CopyBounds(*this);
    return index;
}

int VIPointLight::Copy(VIScene &scene, VIRaster *raster, VISoundDevice *sound, VICollide &collide, int hold)
{
    int index = scene.CreateSprite(type, hold);
    if (index < 0)
        return -1;
    VIPointLight *copy = (VIPointLight *)scene.Sprite(index);
    copy->CopyBounds(*this);
    copy->color = color;
    return index;
}
