// VIRaster::Store2D: save the 2D state kept in the scratchpad.

#include "viraster_class.h"

extern "C" void sceVu0CopyMatrix(void *out, const void *in);

int VIRaster::Store2D()
{
    // PC64: addresses in the PS2's scratchpad
    sceVu0CopyMatrix(&storedModelView, (void *)0x70000000);
    sceVu0CopyMatrix(&storedProjection, (void *)0x70000040);
    storedAmbientOn = *(unsigned char *)0x70000220;
    storedSunOn = *(unsigned char *)0x70000221;
    *(unsigned char *)0x70000220 = 0;
    *(unsigned char *)0x70000221 = 0;
    lightsDirty = 1;
    return 0;
}
