// Constructors of the loader, two sprites and the camera effect. The classes
// are partial: only what the constructors touch is declared.
#include "vicameraeffect.h"
#include "viloader.h"

VILoader::VILoader()
{
    archiveCount = 0;
    archives = 0;
    current = -1;
    buffer = 0;
    allocated = 0;
    bufferSize = 0;
    progress = 0;
}

VISoundSprite::VISoundSprite()
{
    handle = -1;
    type = VISPRITE_SOUND;
    sound = -1;
    attenuation = ATTENUATE_0;
    stamp = 0x10000000;
    pan = 1;
    volume = 1.0f;
}

VIGroupSprite::VIGroupSprite()
{
    type = VISPRITE_GROUP;
}

VICameraEffect::VICameraEffect()
{
    Reset();
    progress = 0;
    speed = 0;
}
