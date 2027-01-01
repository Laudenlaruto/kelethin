// srs/VIRaster.

#include "viraster_class.h"

int VIRaster::InitSPRDoubleBuffer()
{
    // PC64: addresses in the PS2's scratchpad
    spr0 = 0x70000000;
    spr1 = 0x70002000;
    spr = 0x70002000;
    return 0;
}

int VIRaster::SwapSPRBuffer()
{
    if (spr == spr0)
        spr = spr1;
    else
        spr = spr0;
    return spr;
}
