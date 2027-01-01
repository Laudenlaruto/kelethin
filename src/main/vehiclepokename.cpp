// Vehicle::msg_getPokeName (unit main/Vehicle).
#include "vehicle.h"

extern int frameNm;

int Vehicle::msg_getPokeName(unsigned short *out, int key)
{
    lastMsgFrame = frameNm;
    if (hold)
        return 0;
    if (haveRoom() && !isPassenger(key)) {
        if (locked == 0 && driver == -1)
            ustrcpy(out, textGetString("VehicleDrive"));
        else
            ustrcpy(out, textGetString("VehicleRide"));
        return 2;
    }
    return 0;
}
