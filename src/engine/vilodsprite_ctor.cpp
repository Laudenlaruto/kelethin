// Sprite subclass constructors.
#include "visprite.h"

VILODSprite::VILODSprite()
{
    type = VISPRITE_LOD;
    flags = 0;
}

VISkinSprite::VISkinSprite()
{
    type = VISPRITE_SKIN;
    flags = 0;
}
