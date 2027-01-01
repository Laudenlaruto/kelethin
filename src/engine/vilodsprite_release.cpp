// VILODSprite: Release.
#include "viscene.h"

class VIRaster;
class VISoundDevice;
class VICollide;

int VILODSprite::Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide)
{
    if (id) {
        if (dictionary.Remove(*this) < 0)
            return -1;
    }
    for (int i = 0; i < count; i++)
        scene.ReleaseSprite(levels[i].sprite);
    return 0;
}
