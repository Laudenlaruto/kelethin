// VIPad: Init.
#include "vipad.h"

extern "C" int scePadPortOpen(int port, int slot, void *buffer);

extern char PadData[];

int VIPad::Init(int newPort, int newSlot)
{
    int result = scePadPortOpen(newPort, newSlot, PadData);
    if (result != 1)
        return -1;
    port = newPort;
    slot = newSlot;
    vibrating = 0;
    time = 0;
    stopTimeLf = 0;
    stopTimeHf = 0;
    actuators = 0;
    request = 0;
    power[0] = 0;
    power[1] = 0;
    power[2] = 0;
    power[3] = 0;
    power[4] = 0;
    power[5] = 0;
    open = result;
    return 0;
}
