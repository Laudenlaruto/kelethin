// VIRaster::DebugEEMicro.

#include "viraster_class.h"

void VIEEDebugVU1Memory(int start, int end);

int VIRaster::DebugEEMicro()
{
    VIEEDebugVU1Memory(0x12, 0x23);
    VIEEDebugVU1Memory(0x156, 0x167);
    VIEEDebugVU1Memory(0x64, 0x82);
    VIEEDebugVU1Memory(0x83, 0x86);
    VIEEDebugVU1Memory(0x92, 0xB0);
    VIEEDebugVU1Memory(0x25F, 0x27D);
    VIEEDebugVU1Memory(0x1D6, 0x1F6);
    VIEEDebugVU1Memory(0xF2, 0x119);
    VIEEDebugVU1Memory(0x124, 0x14B);
    return 0;
}
