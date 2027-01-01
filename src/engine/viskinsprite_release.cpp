// srs/VISkinSprite: releasing the sprite's resources.
#include "vidictionary.h"
#include "viraster_class.h"
#include "visprite.h"

int VISkinSprite::Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide)
{
    if (id && dictionary.Remove(*this) < 0)
        return -1;
    if (raster) {
        raster->ReleasePrimBuffer(primBuffer, dictionary);
        raster->ReleaseMaterialPal(materialPal, dictionary);
    }
    return 0;
}
