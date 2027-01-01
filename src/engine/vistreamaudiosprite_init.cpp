// VIStreamAudioSprite::Init.

#include "visprite.h"

int VIStreamAudioSprite::Init(const VIBBox &box)
{
    bounds = box;
    sphere.Init(bounds);
    return 0;
}
