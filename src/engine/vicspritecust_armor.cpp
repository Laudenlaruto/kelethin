// VICSpriteCust armor texture table lookup.
#include "vicsprite.h"

VIColor32 VICSpriteCust::Tints[15];

int VICSpriteCust::GetArmorSetTexture(VICSpriteRace race, VICSpriteArmorSet set, VICSpriteTextSlot slot)
{
    if (set != VICSPRITE_ARMOR_NONE) {
        return Armor[set][slot];
    }
    return -1;
}
