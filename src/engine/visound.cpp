// Small members of srs/VISound.
#include "visounddevice.h"

int VISound::Type() const
{
    return type;
}

VIWave *VISound::AsWave()
{
    if (type != WAVE)
        return 0;
    return (VIWave *)this;
}

VIXm *VISound::AsXm()
{
    if (type != XM)
        return 0;
    return (VIXm *)this;
}
