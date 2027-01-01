// VICSprite weapon trail.
#include "vicsprite.h"

int VICSprite::SetWeaponTrail(int on, VIColor32F &color)
{
    trailLook.slot = on;
    trailLook.color = color;
    return 0;
}
