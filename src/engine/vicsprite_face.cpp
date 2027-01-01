// VICSpriteCust::GetFaceResourceID.
#include "vicsprite.h"

int VICSpriteCust::GetFaceResourceID(int face, int variant, VICSpriteRace kind)
{
    return Race[kind][face][variant != 0];
}
