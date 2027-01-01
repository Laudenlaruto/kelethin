// srs/VISceneSoundTrack.
#include "viscene.h"

int VISceneSoundTrack::Init()
{
    if (Clear() < 0)
        return -1;
    return SetTracks();
}
