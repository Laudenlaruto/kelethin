// srs/VIWave.
#include "visounddevice.h"

int VIWave::Destroy()
{
    return Deallocate() < 0 ? -1 : 0;
}
