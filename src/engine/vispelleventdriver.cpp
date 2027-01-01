// Small accessors of srs/VISpellEventDriver.
#include "vispelleffect.h"

void VISpellEffectDriver::SetCameraEffect(VICameraEffect * a0)
{
    camera = a0;
}

void VISpellEffectDriver::SetPlayerActor(ptrint a0)
{
    player = a0;
}

int VISpellEffectDriver::SetCaster(ptrint a0)
{
    caster = a0;
    return 0;
}

int VISpellEffectDriver::SetTarget(ptrint a0)
{
    target = a0;
    return 0;
}

void VISpellEffectDriver::SetVibrateCallback(VIVibrateCallback a0, void *a1)
{
    vibrate = a0;
    vibrateData = a1;
}

int VISpellEffectDriver::Create(VISpellEffect *e, VIScene *s)
{
    effect = e;
    scene = s;
    player = -1;
    camera = 0;
    shaken = 0;
    return 0;
}
