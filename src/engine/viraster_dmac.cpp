// VIRaster::InitDMACHandler.

#include "viraster_class.h"

extern "C" int AddDmacHandler(int cause, int (*handler)(int), int next);
extern "C" int EnableDmac(int cause);

int VIEERasterDMACHandler(int cause);

extern int VIEERasterDMACHandlerID[];

int VIRaster::InitDMACHandler()
{
    // PC64: registers of the PS2
    *(volatile int *)0x1000E010 = 1;
    int id = AddDmacHandler(1, VIEERasterDMACHandler, 0);
    VIEERasterDMACHandlerID[0] = id;
    if (id < 0)
        return -1;
    EnableDmac(1);
    return 0;
}
