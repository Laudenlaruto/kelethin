// Small members of srs/VIStation.
#include "vistation.h"

int VIStation::CheckSound(int handle)
{
    return sound.IsPlaying(handle) != 0;
}

void VIStation::StopEula()
{
    if (current == &eula)
        eulaDone = 1;
}
