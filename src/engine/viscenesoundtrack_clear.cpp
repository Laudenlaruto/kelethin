// VISceneSoundTrack: Clear.
#define VISCENESOUNDTRACK_CLEAR
#include "viscene.h"

int VISceneSoundTrack::Clear()
{
    first = 1;
    volume = 1.0f;
    f8 = -1;
    fadeTime = 15000;
    changed = 0;
    muffled = -1;
    muffledHandle = -1;
    outdoorsTime = 0;
    outdoors = 1.0f;
    states[0].Clear();
    states[1].Clear();
    return 0;
}
