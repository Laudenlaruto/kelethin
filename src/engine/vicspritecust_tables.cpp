// VICSpriteCust: static lookup tables.
#include "vicsprite.h"

int VICSpriteCust::GetHairTexture(int i)
{
    return Hair[i];
}

int VICSpriteCust::GetHelm(VICSpriteArmorSet set)
{
    return Helm[set];
}
