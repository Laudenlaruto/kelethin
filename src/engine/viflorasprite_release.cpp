// srs/VIFloraSprite: releasing the sprite's resources.
#include "visprite.h"
#include "viraster_class.h"

class VIScene;
class VISoundDevice;
class VICollide;

int VIFloraSprite::Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide)
{
    if (id && dictionary.Remove(*this) < 0)
        return -1;
    if (raster) {
        raster->ReleasePrimBuffer(primBuffer, dictionary);
        raster->ReleaseMaterialPal(materialPal, dictionary);
    }
    return 0;
}
