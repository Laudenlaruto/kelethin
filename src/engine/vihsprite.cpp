// Small accessors of srs/VIHSprite.
#include "vihsprite.h"

int VIHSprite::Size()
{
    return nodes.Size();
}

int VIHSprite::IsCenterTransformBlending(VIScene & a0)
{
    return blendTime != 0;
}

int VIHSprite::Root()
{
    if (nodes.Size())
        return 0;
    return End();
}
