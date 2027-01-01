// Vehicle::doSteering (unit main/Vehicle), on its own.
// Exact with inline `min.s`/`max.s` (minF, maxF): retail has the constant first (0x274e18: min.s f0,f0,f12 with 1.0 in f0),
// where C++ (?:, if, <?) puts it second. The same helper as in camera.cpp. See tools/fakematch_exceptions.txt.
#include "vehicle.h"
#include "net.h"
#include "pad.h"
#include "vec.h"
#include "line.h"

extern "C" float atan2f(float, float);
extern "C" float acosf(float);
extern char cutMode;
extern int gameControlPaused;

#define DT (1.0f / 60.0f)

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

// Makes `v` one long; its length before.
static inline float normalize(Point3 &v)
{
    float len = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    v *= 1.0f / len;
    return len;
}

extern struct pad pad[];

// Turns the steering towards what the driver asks for (stick), or towards the path target when the vehicle drives itself.
void Vehicle::doSteering()
{
    if (hold)
        return;
    float diff = steerFast - steerSlow;
    float lim = steerSlow + diff * minF(1.0f, speed / 15.0f);
    float aim;
    if (locked) {
        if (blocker) {
            float d = distanceToPlane(&blocker->path.cur->pos, &blocker->path.cur->normal, &blocker->pos);
            if (0.0f < d)
                aim = lim;
            else
                aim = -lim;
        } else {
            float a = atan2f(aheadDir.x, -aheadDir.y) * 57.2948f;
            float b = atan2f(steerDir.x, -steerDir.y) * 57.2948f;
            float half = lineWidth * 0.5f;
            aim = b - a;
            if (!offLine) {
                float m = lineDist < 0.0f ? -lineDist : lineDist;
                if (half < m) {
                    float x = (m - half) / half * 10.0f;
                    if (lineDist < 0.0f)
                        x = -x;
                    aim += x;
                }
            }
            if (180.0f < aim)
                aim -= 360.0f;
            else if (aim < -180.0f)
                aim += 360.0f;
            if (aim < -lim)
                aim = -lim;
            if (lim < aim)
                aim = lim;
        }
        steer += (aim - steer) * 0.25f * (60.0f * DT);
        return;
    }
    float stick = pad[driver].leftX;
    if (steerTimer)
        steerTimer--;
    if (!steerTimer && (lastStick * stick < 0.0f || (lastStick == 0.0f && stick != 0.0f))) {
        eventSteeringChange();
        steerTimer = 10;
    }
    lastStick = stick;
    if (1.0f < stick)
        stick = 1.0f;
    if (stick < -1.0f)
        stick = -1.0f;
#ifdef FAYDARK_PC
    if (gameControlPaused || (driver != -1 && player[driver].creature && (player[driver].creature->flags & 0x400000)))
#else
    if (gameControlPaused || (player[driver].creature && (player[driver].creature->flags & 0x400000)))
#endif
        stick = 0.0f;
    if (cutMode)
        stick = scriptSteer;
    float ang = 0.0f;
    Point3 v = vel;
    Point3 dir(orient.m[0], orient.m[1], 0.0f);
    normalize(dir);
    float len = normalize(v);
    if (len > 2.0f)
        ang = 90.0f - acosf(dot(v, dir)) * 57.2948f;
    ang *= 0.5f;
    float want;
    if (driver != -1 && (stick < 0.0f ? -stick : stick) > 0.125f)
        want = ang + lim * -stick;
    else
        want = ang;
    float step;
    if (steer < want)
        step = steerRate * DT;
    else if (steer > want)
        step = -steerRate * DT;
    else
        step = 0.0f;
    if (step > 0.0f) {
        if (steer + step > want)
            step = want - steer;
    }
    if (step < 0.0f) {
        if (steer + step < want)
            step = want - steer;
    }
    steer += step;
    if (steer < -lim)
        steer = -lim;
    if (lim < steer)
        steer = lim;
}
