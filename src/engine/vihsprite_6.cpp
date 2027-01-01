// srs/VIHSprite.
#include "vihsprite.h"
#include "viscene.h"

int VIHSprite::AddPlay(int animation, VIScene &scene)
{
    VIHSpriteAnim *a = scene.Animation(animation);
    return AddPlay(animation, a->type, a->playSpeed, scene);
}
