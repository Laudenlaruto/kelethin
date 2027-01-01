// Vehicle::doThrottle (unit main/Vehicle), on its own.
#include "vehicle.h"
#include "net.h"
#include "pad.h"

extern struct pad pad[];
extern int gameControlPaused;
extern signed char cutMode;

// Eases the throttle up while the driver holds accelerate and down otherwise (kicking the engine sound on each end stop);
// a parked vehicle drifts its throttle to match the stop speed.
void Vehicle::doThrottle()
{
    float step = 6.666666031f;
    if (locked) {
        throttle += (speedTarget / topSpeed - speed / topSpeed) * 0.5f * 0.016666667f;
        if (throttle < 0.0f)
            throttle = 0.0f;
        if (throttle > 1.0f)
            throttle = 1.0f;
        return;
    }
    int held;
    if (cutMode) {
        held = scriptGas;
    } else {
        int d = driver;
        if (d == -1 || waiting != 0 || gameControlPaused != 0 || (player[d].creature != 0 && (player[d].creature->flags & 0x400000) != 0))
            held = 0;
        else if (reverse)
            held = pad[d].buttons & 0x80;
        else
            held = pad[d].buttons & 0x40;
    }
    if (gasTimer)
        gasTimer--;
    if (held) {
        if (gasTimer == 0 && throttle == 0.0f) {
            eventGasOn();
            gasTimer = 30;
        }
        throttle += step;
    } else {
        if (gasTimer == 0 && throttle == 1.0f) {
            eventGasOff();
            gasTimer = 30;
        }
        throttle -= step;
    }
    if (throttle < 0.0f)
        throttle = 0.0f;
    if (throttle > 1.0f)
        throttle = 1.0f;
    if (reverse) {
        int dd = driver;
        if (dd == -1)
            reverse = 0;
        if (!held && speed < 1.0f)
            reverse = 0;
#ifdef FAYDARK_PC              // without a driver the original looks in front of the tables, and finds the button pressed there
        if (waiting == 0 && gameControlPaused == 0
            && (dd == -1 || ((player[dd].creature == 0 || (player[dd].creature->flags & 0x400000) == 0) && (pad[dd].buttons & 0x40)))) {
#else
        if (waiting == 0 && gameControlPaused == 0
            && (player[dd].creature == 0 || (player[dd].creature->flags & 0x400000) == 0)
            && (pad[dd].buttons & 0x40)) {
#endif
            if (speed < 4.0f)
                reverse = 0;
            else
                brake = 1.0f;
        }
    }
}
