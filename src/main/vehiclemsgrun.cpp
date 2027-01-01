// Vehicle::msg_run (unit main/Vehicle), on its own.
// Exact with inline `min.s`/`max.s` (minF, maxF): retail has the constant first (0x270bf4: min.s f12,f12,f1 with 15.0 in f12; 0x270bf8: max.s f12,f22,f12 with -15.0 in f22),
// where C++ (?:, if, <?) puts it second. The same helper as in camera.cpp. See tools/fakematch_exceptions.txt.
#include "vehicle.h"
#include "net.h"
#include "pad.h"
#include "vec.h"

int objectIsOffGrid(GameObject *o);
extern int localNmPlayersAlive;
extern int frameNm;
extern int gameControlPaused;
unsigned short *textGetString(char *key);
void hudSetInfoMessage(unsigned short *msg, int time, int who, char flag);
void hudClearInfoMessage();
int hudInfoMessageShowing();
int gameButtonToIcon(int button);
void usprintf(unsigned short *out, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g, float h);
int netPlayerIsConnected(int who);

static inline float minF(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a < b ? a : b;
#else
    asm("min.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}

static inline float maxF(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a > b ? a : b;
#else
    asm("max.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}

static inline double dabs(double d)
{
    if (d < 0.0)
        d = -d;
    return d;
}

extern struct pad pad[];

// One frame of the vehicle: waiting and help messages, the force pipeline, wall and ground collision retries, then each rider's
// camera nudge.
void Vehicle::msg_run()
{
    if (objectIsOffGrid(this))
        return;
    if (boardDelay != 0.0f) {
        boardDelay -= 60.0f * (1.0f / 60.0f);
        if (boardDelay < 0.0f)
            boardDelay = 0.0f;
    }
    if (gameLineUpdatePosition(&path)) {
        Point3 t(0.0f, -sizeZ * 0.5f, 0.0f);
        matTransform(&nose, &orient, &t);
        nose += pos;
    }
    if (localNmPlayersAlive >= 2 && !locked && driver != -1 && seatsTaken != localNmPlayersAlive) {
        waiting = 1;
        hudSetInfoMessage(textGetString("vehicleWait"), 180, driver, 0);
    } else if (waiting) {
        waiting = 0;
        hudClearInfoMessage();
    }
    if (!waiting && helpPending && !hold && !hudInfoMessageShowing()) {
        unsigned short buf[256];
        helpPending = 0;
        unsigned short *fmt = textGetString("vehicleHelpDriver");
        float a = gameButtonToIcon(0x40);
        float b = gameButtonToIcon(0x80);
        usprintf(buf, fmt, a, b, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        hudSetInfoMessage(buf, 300, driver, 0);
    }
    startForces();
    if (locked)
        doAI();
    doSteering();
    doBrakes();
    doThrottle();
    if (!doMyUniqueForces()) {
        doSuspension();
        doDriveline();
        doMisc();
    }
    eventCurRPM();
    if (hold || (!forced && throttle == 0.0f && speed < 0.25f)) {
        vel.x = vel.y = vel.z = 0.0f;
    } else {
        getNewRotAndPos(&forceAcc, &torqueAcc, 1.0f / 60.0f, 0, 0);
    }
    forced = 0;
    int bounces = 0;
    int tries = 0;
    for (;;) {
        while (checkWallCollision()) {
            getNewRotAndPos(&forceAcc, &torqueAcc, 1.0f / 60.0f, 0, 0);
            if (tries++ >= 4)
                break;
        }
        if (tries >= 4)
            backup();
        if (hitTimer)
            hitTimer--;
        if (!finalizePosition())
            break;
        if (bounces++ >= 3)
            break;
        getNewRotAndPos(&forceAcc, &torqueAcc, 1.0f / 60.0f, 0, 0);
        tries = 0;
    }
    checkVehicleCollision();

    for (int i = 0; i < seatCount; i++) {
        int who = seatKey[i];
        if (who != -1) {
            if (!hold) {
                if (!player[who].creature || (player[who].creature->flags & 8) || !netPlayerIsConnected(who)) {
                    removePassenger(who);
                } else if ((pad[who].pressed & 0x10) && boardedFrame[who] != frameNm && !gameControlPaused
                           && (!player[who].creature || !(player[who].creature->flags & 0x400000))) {
                    player[who].blank.leaveVehicle = 20;
                    removePassenger(who);
                }
            }
            if (riders[i] && !gameControlPaused
                && (!player[who].creature || !(player[who].creature->flags & 0x400000))) {
                Rider *r = riders[i];
                r->yaw += -pad[who].leftX * 3.0f;
                r->pitch -= pad[who].leftY;
                r->pitch = maxF(-15.0f, minF(15.0f, r->pitch));
            }
        } else {
            Rider *r = riders[i];
            if (r && r->pitch != 0.0f) {
                r->pitch *= 0.84999993f;
                if (dabs(r->pitch) < 1.0)
                    r->pitch = 0.0f;
            }
        }
    }
}
