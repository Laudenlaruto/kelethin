// VIPad: ending the shaking when its time is over.
#include "vipad.h"

extern "C" int scePadSetActDirect(int port, int slot, const unsigned char *data);

int VIPad::Process(long now)
{
    time = now;
    if (IsReady()) {
        if (stopTimeLf && stopTimeLf < now) {
            power[1] = 0;
            stopTimeLf = 0;
            vibrating = 1;
        }
        if (stopTimeHf && stopTimeHf < now) {
            power[0] = 0;
            stopTimeHf = 0;
            vibrating = 1;
        }
        if (vibrating) {
            scePadSetActDirect(port, slot, power);
            vibrating = 0;
        }
    }
    return 0;
}
