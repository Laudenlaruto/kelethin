// srs/VISceneSoundTrack.
#include "viscene.h"

int VISceneSoundTrackState::Clear()
{
    state = 0;
    time = 0;
    from = 0;
    volume = 0;
    transfer = -1;
    handle = -1;
    track = 0;
    sound = -1;
    return 0;
}
