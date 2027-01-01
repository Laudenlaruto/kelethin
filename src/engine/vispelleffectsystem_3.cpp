// srs/VISpellEffectSystem.
#include "vispelleffectsystem.h"

VISpellEffectSystem::VISpellEffectPbi *VISpellEffectSystem::Playback(int id)
{
    VISpellEffectPbi *playback = active[(id & 0xFF) % 24];
    if (playback && playback->id == id)
        return playback;
    return 0;
}
