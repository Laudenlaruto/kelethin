// srs/VIHSprite.
#include "vihsprite.h"

int VIHSprite::SetPlaySpeed(int index, float speed)
{
    VIHSpritePlay &p = plays[index];
    p.speed = speed;
    return PrecalcPlayback(index) < 0 ? -1 : 0;
}
