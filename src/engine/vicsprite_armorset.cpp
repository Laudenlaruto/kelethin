// VICSprite::SetArmorSet.
#include "vicsprite.h"

class VIScene;

int VICSprite::SetArmorSet(VICSpriteArmorSet set, VICSpriteTint tint, VIScene &scene)
{
    for (int slot = 0; slot < 6; slot++)
        SetArmorSlot((VICSpriteArmorSlot)slot, set, tint, scene);
    return 0;
}
