// More sprite subclass constructors.
#include "visprite.h"

VIPointSprite::VIPointSprite()
{
    type = VISPRITE_POINT;
    pointType = VIPOINT_0;
}

VIFloraSprite::VIFloraSprite()
{
    type = (VISpriteType)0xD;
    primBuffer = -1;
    materialPal = -1;
}

VISimpleSprite::VISimpleSprite()
{
    type = VISPRITE_SIMPLE;
    primBuffer = -1;
    collBuffer = -1;
    materialPal = -1;
}

VIStreamAudioSprite::VIStreamAudioSprite()
{
    type = (VISpriteType)0xC;
    looping = 1;
    priority = PRIORITY_0;
    name[0] = 0;
}
