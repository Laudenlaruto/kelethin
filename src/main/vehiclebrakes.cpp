// Vehicle::doBrakes (unit main/Vehicle), on its own.
#include "vehicle.h"
#include "net.h"
#include "pad.h"

extern struct pad pad[];
extern int gameControlPaused;

// Eases the brake on and off: on while the driver holds the button (or the game is paused or the driver is stunned), off
// otherwise; a parked vehicle is fully braked until it slows below its stop speed.
void Vehicle::doBrakes()
{
    if (locked) {
        if (speed > speedTarget)
            brake = 1.0f;
        else
            brake = 0.0f;
        return;
    }
    if (reverse)
        return;
    int d = driver;
    if (d == -1
        || !((pad[d].buttons & 0x80) == 0 || gameControlPaused != 0
             || (player[d].creature != 0 && (player[d].creature->flags & 0x400000) != 0))
        || waiting != 0) {
        brake += 0.03333333135f;
        if (d != -1 && speed < 2.0f) {
            brake = 0.0f;
            reverse = 1;
        }
    } else {
        brake -= 0.1333333254f;
    }
    if (brake < 0.0f)
        brake = 0.0f;
    if (brake > 1.0f)
        brake = 1.0f;
}
