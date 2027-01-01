// srs/VISpellEffectSystem.
#include "vispelleffectsystem.h"

void VISpellEffectSystem::DeletePlayback(VISpellEffectPbi *playback)
{
    playback->Remove();
    unused.AddTail(playback);
}
