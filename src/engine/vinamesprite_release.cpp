// srs/VINameSprite: releasing the sprite's resources.
#include "visprite.h"
#include "viraster_class.h"

class VIScene;
class VISoundDevice;
class VICollide;

int VINameSprite::Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide)
{
    if (id && dictionary.Remove(*this) < 0)
        return -1;
    if (raster) {
        if (raster->ReleaseFont(font, dictionary) < 0)
            return -1;
    }
    return 0;
}
