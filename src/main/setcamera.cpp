// setCamera (unit main/findCutDialog): the camera of a cutscene.
#define CUT_SCENE_FIELDS
#include "resource.h"
#include "vec.h"
#include "math3d.h"
#include "texture.h"
#include "findcutdialog.h"

extern Point3 worldCameraPos;
extern _worldHeader *world;
void matIdent(Matrix34 *m);
void matRot(Matrix34 *m, int axis, short angle);
void worldPrecacheWorld(_worldHeader *w, Matrix34 *m);
void engineSetScreenColor(int r, int g, int b, int a);
void engineSetBlur(int n);
void coreStartSwitchScene(int n);

// The minimum as the EE computes it (retail: 0x18bc40, 0x18bc58; 0x18be18, 0x18be30).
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

static inline int lesser(int a, int b) { return a < b ? a : b; }
static inline int greater(int a, int b) { return a < b ? b : a; }

// The last camera action of kind `sub` up to `time`, and the first one from `time` on; both look from action `i` on.
static inline Action *prevAction(int i, const int sub, float time)
{
    while (i < nmActions && action[i].time < time)
        i++;
    for (; i >= 0; i--) {
        if (action[i].id != -100)
            continue;
        if (action[i].sub != sub)
            continue;
        if (action[i].time <= time)
            return &action[i];
    }
    return 0;
}
static inline Action *nextAction(int i, const int sub, float time)
{
    while (i > 0 && time <= action[i].time)
        i--;
    for (; i < nmActions; i++) {
        if (action[i].id != -100)
            continue;
        if (action[i].sub != sub)
            continue;
        if (time <= action[i].time)
            return &action[i];
    }
    return 0;
}

static inline Point3 actionPlace(Action *a) { return Point3(a->args[0], a->args[1], a->args[2]); }
// Places the camera of the running scene at `time`. Its place (camera actions of kind 0), yaw (1), pitch (2), roll (8) and field of view (9) follow
// curves through their actions: the speed at an action comes from its neighbours, and is 0 where the scene has a stop (kind 4) or a cut (kind 5).
// Then the camera looks at an actor (kind 3), the screen flashes (7) and blurs (10). At a cut the scene behind it is loaded ahead.
void setCamera(float time)
{
    Point3 nextPos = worldCameraPos;
    int nextYaw = myYaw;
    int nextPitch = myPitch;
    bool precache = false;
    bool cut = false;
    // The place.
    {
        Action *a = prevAction(displayActionPos, 0, time);
        Action *before;
        if (a)
            before = prevAction(displayActionPos, 0, a->time - 0.01f);
        else
            before = 0;
        float at;
        if (a)
            at = a->time + 0.01f;
        else
            at = time;
        Action *b = nextAction(displayActionPos, 0, at);
        Action *after;
        if (b)
            after = nextAction(displayActionPos, 0, b->time + 0.01f);
        else
            after = 0;
        if (a) {
            if (b) {
                Point3 from;
                Point3 to;
                from = actionPlace(a);
                to = actionPlace(b);
                float length = b->time - a->time;
                Action *stopA = nextAction(a - action, 4, a->time);
                Action *cutA = nextAction(a - action, 5, a->time);
                Action *cutB = nextAction(b - action, 5, b->time);
                if (cutA && cutA->time == a->time && time - cutA->time < 0.04f && displayCutPos < cutA->time) {
                    displayCutPos = cutA->time;
                    cut = true;
                }
                Point3 speedA;
                if (!before || (stopA && stopA->time == a->time) || (cutA && cutA->time == a->time) || (cutB && cutB->time == b->time))
                    speedA = Point3(0.0f, 0.0f, 0.0f);
                else {
                    Point3 last = actionPlace(before);
                    float scale = length / (a->time - before->time);
                    speedA = ((to - from) + (from - last) * scale) * 0.5f;
                }
                Action *stopB = nextAction(b - action, 4, b->time);
                Action *cutC = 0;
                if (after)
                    cutC = nextAction(after - action, 5, after->time);
                Point3 speedB;
                if (!after || (stopB && stopB->time == b->time) || (cutB && cutB->time == b->time))
                    speedB = Point3(0.0f, 0.0f, 0.0f);
                else {
                    Point3 next = actionPlace(after);
                    float scale = length / (after->time - b->time);
                    speedB = ((next - to) * scale + (to - from)) * 0.5f;
                }
                if (cutB && cutB->time == b->time) {
                    nextPos = to;
                    precache = true;
                    to = from;
                }
                if (cutC && cutC->time == after->time)
                    speedB = Point3(0.0f, 0.0f, 0.0f);
                float t = (time - a->time) / length;
                cutCameraPos.x = evalHermite(t, from.x, to.x, speedA.x, speedB.x);
                cutCameraPos.y = evalHermite(t, from.y, to.y, speedA.y, speedB.y);
                cutCameraPos.z = evalHermite(t, from.z, to.z, speedA.z, speedB.z);
            } else {
                cutCameraPos.x = a->args[0];
                cutCameraPos.y = a->args[1];
                cutCameraPos.z = a->args[2];
            }
        }
    }
    // The yaw.
    {
        Action *a = prevAction(displayActionPos, 1, time);
        Action *before;
        if (a)
            before = prevAction(displayActionPos, 1, a->time - 0.01f);
        else
            before = 0;
        float at;
        if (a)
            at = a->time + 0.01f;
        else
            at = time;
        Action *b = nextAction(displayActionPos, 1, at);
        Action *after;
        if (b)
            after = nextAction(displayActionPos, 1, b->time + 0.01f);
        else
            after = 0;
        myYaw = -0x2000;
        if (a) {
            if (b) {
                float from = a->args[0];
                float to = b->args[0];
                while (to - from > 32768.0f)
                    to -= 65536.0f;
                while (to - from < -32768.0f)
                    to += 65536.0f;
                float length = b->time - a->time;
                Action *stopA = nextAction(a - action, 4, a->time);
                Action *cutA = nextAction(a - action, 5, a->time);
                Action *cutB = nextAction(b - action, 5, b->time);
                if (cutA && cutA->time == a->time && time - cutA->time < 0.04f && displayCutPos < cutA->time) {
                    displayCutPos = cutA->time;
                    cut = true;
                }
                float speedA;
                if (!before || (stopA && stopA->time == a->time) || (cutA && cutA->time == a->time) || (cutB && cutB->time == b->time))
                    speedA = 0.0f;
                else {
                    float last = before->args[0];
                    while (last - from > 32768.0f)
                        last -= 65536.0f;
                    while (last - from < -32768.0f)
                        last += 65536.0f;
                    speedA = ((to - from) + (from - last) * (length / (a->time - before->time))) * 0.5f;
                }
                Action *stopB = nextAction(b - action, 4, b->time);
                Action *cutC = 0;
                if (after)
                    cutC = nextAction(after - action, 5, after->time);
                float speedB;
                if (!after || (stopB && stopB->time == b->time) || (cutB && cutB->time == b->time))
                    speedB = 0.0f;
                else {
                    float next = after->args[0];
                    while (next - to > 32768.0f)
                        next -= 65536.0f;
                    while (next - to < -32768.0f)
                        next += 65536.0f;
                    speedB = ((next - to) * (length / (after->time - b->time)) + (to - from)) * 0.5f;
                }
                if (cutB && cutB->time == b->time) {
                    nextYaw = (int)to;
                    to = from;
                    precache = true;
                }
                if (cutC && cutC->time == after->time)
                    speedB = 0.0f;
                myYaw = (int)evalHermite((time - a->time) / length, from, to, speedA, speedB);
            } else
                myYaw = a->args[0];
        }
    }
    // The pitch.
    {
        Action *a = prevAction(displayActionPos, 2, time);
        Action *before;
        if (a)
            before = prevAction(displayActionPos, 2, a->time - 0.01f);
        else
            before = 0;
        float at;
        if (a)
            at = a->time + 0.01f;
        else
            at = time;
        Action *b = nextAction(displayActionPos, 2, at);
        Action *after;
        if (b)
            after = nextAction(displayActionPos, 2, b->time + 0.01f);
        else
            after = 0;
        myPitch = 10000;
        if (a) {
            if (b) {
                float from = a->args[0];
                float to = b->args[0];
                while (to - from > 32768.0f)
                    to -= 65536.0f;
                while (to - from < -32768.0f)
                    to += 65536.0f;
                float length = b->time - a->time;
                Action *stopA = nextAction(a - action, 4, a->time);
                Action *cutA = nextAction(a - action, 5, a->time);
                Action *cutB = nextAction(b - action, 5, b->time);
                float speedA;
                if (!before || (stopA && stopA->time == a->time) || (cutA && cutA->time == a->time) || (cutB && cutB->time == b->time))
                    speedA = 0.0f;
                else {
                    float last = before->args[0];
                    speedA = ((to - from) + (from - last) * (length / (a->time - before->time))) * 0.5f;
                }
                Action *stopB = nextAction(b - action, 4, b->time);
                Action *cutC = 0;
                if (after)
                    cutC = nextAction(after - action, 5, after->time);
                float speedB;
                if (!after || (stopB && stopB->time == b->time) || (cutB && cutB->time == b->time))
                    speedB = 0.0f;
                else {
                    float next = after->args[0];
                    speedB = ((next - to) * (length / (after->time - b->time)) + (to - from)) * 0.5f;
                }
                if (cutB && cutB->time == b->time) {
                    nextPitch = (int)to;
                    to = from;
                    precache = true;
                }
                if (cutC && cutC->time == after->time)
                    speedB = 0.0f;
                myPitch = (int)evalHermite((time - a->time) / length, from, to, speedA, speedB);
            } else
                myPitch = a->args[0];
        }
    }
    // The roll, in degrees.
    {
        Action *a = prevAction(displayActionPos, 8, time);
        Action *before;
        if (a)
            before = prevAction(displayActionPos, 8, a->time - 0.01f);
        else
            before = 0;
        float at;
        if (a)
            at = a->time + 0.01f;
        else
            at = time;
        Action *b = nextAction(displayActionPos, 8, at);
        Action *after;
        if (b)
            after = nextAction(displayActionPos, 8, b->time + 0.01f);
        else
            after = 0;
        myRoll = 0;
        if (a) {
            if (b) {
                float from = a->args[0];
                float to = b->args[0];
                while (to - from > 32768.0f)
                    to -= 65536.0f;
                while (to - from < -32768.0f)
                    to += 65536.0f;
                float length = b->time - a->time;
                Action *stopA = nextAction(a - action, 4, a->time);
                Action *cutA = nextAction(a - action, 5, a->time);
                Action *cutB = nextAction(b - action, 5, b->time);
                float speedA;
                if (!before || (stopA && stopA->time == a->time) || (cutA && cutA->time == a->time) || (cutB && cutB->time == b->time))
                    speedA = 0.0f;
                else {
                    float last = before->args[0];
                    speedA = ((to - from) + (from - last) * (length / (a->time - before->time))) * 0.5f;
                }
                Action *stopB = nextAction(b - action, 4, b->time);
                Action *cutC = 0;
                if (after)
                    cutC = nextAction(after - action, 5, after->time);
                float speedB;
                if (!after || (stopB && stopB->time == b->time) || (cutB && cutB->time == b->time))
                    speedB = 0.0f;
                else {
                    float next = after->args[0];
                    speedB = ((next - to) * (length / (after->time - b->time)) + (to - from)) * 0.5f;
                }
                if (cutB && cutB->time == b->time) {
                    precache = true;
                    to = from;
                }
                if (cutC && cutC->time == after->time)
                    speedB = 0.0f;
                myRoll = (int)(evalHermite((time - a->time) / length, from, to, speedA, speedB) * 182.0f);
            } else
                myRoll = a->args[0] * 182;
        }
    }
    // The field of view.
    {
        Action *a = prevAction(displayActionPos, 9, time);
        Action *before;
        if (a)
            before = prevAction(displayActionPos, 9, a->time - 0.01f);
        else
            before = 0;
        float at;
        if (a)
            at = a->time + 0.01f;
        else
            at = time;
        Action *b = nextAction(displayActionPos, 9, at);
        Action *after;
        if (b)
            after = nextAction(displayActionPos, 9, b->time + 0.01f);
        else
            after = 0;
        myFOV = 50.0f;
        if (a) {
            if (b) {
                float from = a->args[0];
                float to = b->args[0];
                float length = b->time - a->time;
                Action *stopA = nextAction(a - action, 4, a->time);
                Action *cutA = nextAction(a - action, 5, a->time);
                Action *cutB = nextAction(b - action, 5, b->time);
                float speedA;
                if (!before || (stopA && stopA->time == a->time) || (cutA && cutA->time == a->time) || (cutB && cutB->time == b->time))
                    speedA = 0.0f;
                else {
                    float last = before->args[0];
                    speedA = ((to - from) + (from - last) * (length / (a->time - before->time))) * 0.5f;
                }
                Action *stopB = nextAction(b - action, 4, b->time);
                Action *cutC = 0;
                if (after)
                    cutC = nextAction(after - action, 5, after->time);
                float speedB;
                if (!after || (stopB && stopB->time == b->time) || (cutB && cutB->time == b->time))
                    speedB = 0.0f;
                else {
                    float next = after->args[0];
                    speedB = ((next - to) * (length / (after->time - b->time)) + (to - from)) * 0.5f;
                }
                if (cutB && cutB->time == b->time) {
                    to = from;
                }
                if (cutC && cutC->time == after->time)
                    speedB = 0.0f;
                myFOV = evalHermite((time - a->time) / length, from, to, speedA, speedB);
            } else
                myFOV = a->args[0];
        }
    }
    // Looking at an actor (-1: where the camera would look anyway).
    {
        Action *a = prevAction(displayActionPos, 3, time);
        float at;
        if (a)
            at = a->time + 0.01f;
        else
            at = time;
        Action *b = nextAction(displayActionPos, 3, at);
        if (a || b) {
            float start = a ? a->time : 0.0f;
            float end = b ? b->time : 1000000.0f;
            float yawA, pitchA;
            if (!a || a->args[0] == -1) {
                yawA = myYaw;
                pitchA = myPitch;
            } else {
                Point3 who = actor[a->args[0]].object->pos;
                who.z += actor[a->args[0]].object->height * 0.5f;
                yawA = iatan2(who.y - cutCameraPos.y, who.x - cutCameraPos.x);
                pitchA = iatan2(who.z - cutCameraPos.z, dist2D(&cutCameraPos, &who));
                yawA = 16384.0f - yawA;
                pitchA = -pitchA;
            }
            float yawB, pitchB;
            if (!b || b->args[0] == -1) {
                yawB = myYaw;
                pitchB = myPitch;
            } else {
                Point3 who = actor[b->args[0]].object->pos;
                who.z += actor[b->args[0]].object->height * 0.5f;
                yawB = iatan2(who.y - cutCameraPos.y, who.x - cutCameraPos.x);
                pitchB = iatan2(who.z - cutCameraPos.z, dist2D(&cutCameraPos, &who));
                yawB = 16384.0f - yawB;
                pitchB = -pitchB;
            }
            float t = evalHermite((time - start) / (end - start), 0.0f, 1.0f, 0.0f, 0.0f);
            while (yawB - yawA > 32768.0f)
                yawB -= 65536.0f;
            while (yawB - yawA < -32768.0f)
                yawB += 65536.0f;
            myYaw = (int)(yawA + (yawB - yawA) * t);
            myPitch = (int)(pitchA + (pitchB - pitchA) * t);
        }
    }
    // A flash: the screen gets brighter around the action.
    {
        Action *a = prevAction(displayActionPos, 7, time);
        Action *b = nextAction(displayActionPos, 7, time);
        float away = 100000.0f;
        if (a)
            away = minF(away, fabsf(a->time - time));
        if (b)
            away = minF(away, fabsf(b->time - time));
        int light = lesser((int)(away * 200.0f), 128) - 128;
        engineSetScreenColor(light, light, light, 0);
    }
    // The blur, strongest at the action.
    {
        Action *a = prevAction(displayActionPos, 10, time);
        Action *b = nextAction(displayActionPos, 10, time);
        float away = 100000.0f;
        if (a)
            away = minF(away, fabsf(a->time - time));
        if (b)
            away = minF(away, fabsf(b->time - time));
        int blur = 150 - (int)(away * 100.0f);
        engineSetBlur(lesser(110, greater(blur, 0)));
    }
    if (cut)
        coreStartSwitchScene(4);
    if (precache) {
        Matrix34 m;
        matIdent(&m);
        matRot(&m, 0, nextPitch + 16339);
        matRot(&m, 2, nextYaw);
        matTrans(&m, -nextPos.x, -nextPos.y, -nextPos.z);
        worldPrecacheWorld(world, &m);
    }
}
