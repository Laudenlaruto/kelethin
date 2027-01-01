// srs/VISetup.
#include "visetup.h"

int VISetup::MainLoop()
{
    int result = MainLoopBegin();
    if (MainLoopEnd() < 0)
        return -1;
    return result;
}
