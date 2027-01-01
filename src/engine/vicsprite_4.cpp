// srs/VICSprite.
#include "vicsprite.h"

VICSpriteAttackType VICSprite::GetItemAttackType(VICSpriteAttachSlot slot)
{
    return items[slot].type;
}

int VICSprite::GetItemProjectile(VICSpriteAttachSlot slot)
{
    return items[slot].sprite;
}

int VICSprite::ItemHasProjectile(VICSpriteAttachSlot slot)
{
    return items[slot].sprite != -1;
}
