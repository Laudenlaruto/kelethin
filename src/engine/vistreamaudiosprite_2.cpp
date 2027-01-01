// srs/VIStreamAudioSprite.
#include "vidictionary.h"
#include "visprite.h"

class VIScene;
class VIRaster;
class VISoundDevice;
class VICollide;

int VIStreamAudioSprite::Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide)
{
    if (id && dictionary.Remove(*this) < 0)
        return -1;
    return 0;
}
