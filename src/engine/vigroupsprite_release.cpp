// srs/VIGroupSprite: releasing the group's sprites.
#include "viscene.h"

int VIGroupSprite::Release(VIScene &scene, VIDictionary &dictionary, VIRaster *raster, VISoundDevice *sound, VICollide &collide)
{
    if (id && dictionary.Remove(*this) < 0)
        return -1;
    for (int i = 0; i < count; i++)
        scene.ReleaseSprite(members[i].sprite);
    return 0;
}
