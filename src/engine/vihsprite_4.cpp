// srs/VIHSprite.
#include "vihsprite.h"
#include "viscene.h"

int VIHSprite::IsCenterTransformBlendComplete(VIScene &scene)
{
    if (!blendTime || scene.GetTime() - blendStart > blendTime)
        return 1;
    return 0;
}
