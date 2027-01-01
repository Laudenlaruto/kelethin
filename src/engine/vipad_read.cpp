// VIPad::Read: the state of the pad, and its buttons and sticks as numbers from 0 to 1.
#include "vipad.h"

extern "C" {
void printf(const char *format, ...);
int scePadGetReqState(int port, int slot);
int scePadGetState(int port, int slot);
int scePadInfoMode(int port, int slot, int term, int offset);
int scePadInfoAct(int port, int slot, int actuator, int term);
int scePadSetActAlign(int port, int slot, const char *data);
int scePadSetActDirect(int port, int slot, const unsigned char *data);
int scePadSetMainMode(int port, int slot, int offset, int lock);
int scePadRead(int port, int slot, unsigned char *data);
}

enum { PAD_REQUEST_COMPLETE, PAD_REQUEST_FAILED, PAD_REQUEST_BUSY };
enum { PAD_STATE_FIND = 2, PAD_STATE_STABLE = 6 };

int VIPad::Read(VIConsolePad &pad)
{
    static char act_align[6] = { 0, 1, -1, -1, -1, -1 };
    const char *names[8] = { "DISCONNECT", "FINDPAD", "FINDCTP1", "", "", "EXECCMD", "STABLE", "ERROR" };

    if (request) {
        int result = scePadGetReqState(port, slot);
        if (result != PAD_REQUEST_COMPLETE) {
            if (result == PAD_REQUEST_BUSY)
                return 0;
            actuators = 0;
        }
        request = 0;
    }
    int now = scePadGetState(port, slot);
    state = now;
    if (now == PAD_STATE_FIND || now == PAD_STATE_STABLE) {
        int id = scePadInfoMode(port, slot, 1, 0);
        if (id) {
            int extended = scePadInfoMode(port, slot, 2, 0);
            if (extended > 0)
                id = extended;
        }
        if (actuators == -1) {
            actuators = scePadInfoAct(port, slot, -1, 0);
            if (actuators == 2 && id == 7 && scePadInfoAct(port, slot, 0, 3) == 0 && scePadInfoAct(port, slot, 1, 3) > 0
                && scePadSetActAlign(port, slot, act_align) == 1)
                request = 1;
            else
                actuators = 0;
        }
        if (id != 7) {
            scePadSetMainMode(port, slot, 1, 3);
        } else {
            if (scePadRead(port, slot, data) <= 0 || data[0])
                return 0;
            pad.rightX = ScaleStick(data[4]);
            pad.rightY = ScaleStick(data[5]);
            pad.leftX = ScaleStick(data[6]);
            pad.leftY = ScaleStick(data[7]);
            pad.up = (~data[3] >> 4) & 1;
            pad.down = (~data[3] >> 7) & 1;
            pad.left = (~data[3] >> 6) & 1;
            pad.right = (~data[3] >> 5) & 1;
            pad.square = (~data[2] >> 7) & 1;
            pad.cross = (~data[2] >> 6) & 1;
            pad.circle = (~data[2] >> 5) & 1;
            pad.triangle = (~data[2] >> 4) & 1;
            pad.l3 = (~data[3] >> 2) & 1;
            pad.select = (~data[3] >> 3) & 1;
            pad.start = ~data[3] & 1;
            pad.r3 = (~data[3] >> 1) & 1;
            pad.r1 = (~data[2] >> 3) & 1;
            pad.l2 = ~data[2] & 1;
            pad.r2 = (~data[2] >> 1) & 1;
            pad.l1 = (~data[2] >> 2) & 1;
            return 1;
        }
    } else {
        if (IsReady()) {
            power[0] = 0;
            power[1] = 0;
            scePadSetActDirect(port, slot, power);
        }
        power[0] = 0;
        power[1] = 0;
        vibrating = 0;
        stopTimeLf = 0;
        stopTimeHf = 0;
        actuators = -1;
        printf("pad not ready (%s)\n", names[now]);
    }
    return 0;
}
