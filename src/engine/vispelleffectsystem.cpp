// Small accessors of srs/VISpellEffectSystem.
#include "vispelleffect.h"

void VISpellEffectSystem::SetCameraEffect(VICameraEffect * a0)
{
    camera = a0;
}

void VISpellEffectSystem::SetPlayerActor(ptrint a0)
{
    player = a0;
}

VIVibrateCallback VISpellEffectSystem::SetVibrateCallback(VIVibrateCallback a0, void *a1)
{
    VIVibrateCallback old = callback;
    callback = a0;
    context = a1;
    return old;
}

VISpellEffectSystem::VISpellEffectPbi *VISpellEffectSystem::FirstPlayback()
{
    return playing.head->next ? (VISpellEffectPbi *)playing.head : 0;
}

VISpellEffect *VISpellEffectSystem::SpellEffect(int a0)
{
    return effects[a0];
}

int VISpellEffectSystem::ShareSpellEffect(int a0)
{
    effects[a0]->users++;
    return 0;
}

int VISpellEffectSystem::IsPlaying(int a0)
{
    return Playback(a0) != 0;
}

VISpellEffectDriver *VISpellEffectSystem::SpellEffectDriver(int a0)
{
    VISpellEffectPbi *p = Playback(a0);
    if (p) {
    return p->driver;
    }
    return 0;
}
