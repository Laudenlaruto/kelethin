// srs/VICameraEffect, srs/VINameSprite, srs/VICSpriteCust and others: small functions.
#include "vicsprite.h"
#include "vicameraeffect.h"

void VICameraEffect::BeginManual(const VIVect3 &xyz, const VIVect3 &hpr, float seconds)
{
    manualXyz = xyz;
    manualHpr = hpr;
    if (seconds == 0.0f) {
        speed = 0.0f;
        progress = 1.0f;
    } else {
        progress = 0.0f;
        speed = 1.0f / seconds;
    }
}

int VINameSprite::Clear()
{
    lodOffDistance = 22.0f;
    type = VISPRITE_NAME;
    font = -1;
    name[0] = 0;
    color.Set(1.0f, 1.0f, 1.0f, 1.0f);
    return 0;
}

extern "C" void scePrintf(const char *format, ...);
extern int D_01190BD0;

int VICSpriteCust::GetRobeTexture(int robe, VICSpriteTextSlot slot)
{
    if (robe >= 4)
        robe = 0;
    if (slot == (VICSpriteTextSlot)0)
        return Robe[robe][0];
    if (slot == (VICSpriteTextSlot)3)
        return Robe[robe][1];
    return -1;
}

const VIColor32 &VICSpriteCust::GetTintColor(VICSpriteTint tint)
{
    return Tints[tint];
}
