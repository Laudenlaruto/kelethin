// VISpellEffectSystem: Clear.
#include "viscene.h"

class VIDictionary;

int VISpellEffectSystem::Clear()
{
    if (ready) {
        VISpellEffectPbi *playback = FirstPlayback();
        while (playback) {
            VISpellEffectPbi *next = NextPlayback(playback);
            Stop(playback->id);
            playback = next;
        }
        ReleaseAllSpellEffects(*scene->dictionary);
        ready = 0;
    }
    camera = 0;
    return 0;
}
