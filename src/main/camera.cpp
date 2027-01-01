// Unit main/Camera (the functions whose only view of the camera is a couple of fields).

#include "math3d.h"
#include "vec.h"
#include "vecptr.h"

// The smaller of two, by the EE's own instruction: retail runs it even where both values are known to be 1.0 (Camera::DisableZooming),
// which a minimum written in C++ would not survive.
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

#include "camera.h"
#include "playergold.h"
#include "playerclass.h"
#include "pad.h"

#include "map.h"

extern int gameShowEnemiesInMap;

// Switches mode (1 follows the players, 3..5 are the map views, which uncover the whole map).
void Camera::SetMode(int newMode)
{
    if (newMode == 1) {
        f38 = 0;
        f3C = 0;
        f98 = 0;
    } else if ((unsigned)(newMode - 3) < 3) {
        map::revealEntireMap();
        gameShowEnemiesInMap = 1;
    }
    mode = newMode;
}

class GameObject;
void objectFindObject(char *name, GameObject **out, int n);
float icos(int a);
float isin(int a);
extern int frameNm;

// Cutscene camera on the "InnoruukB" object: sways the angles and aims at it, then backs off along the view axis.
void Camera::doInnorukCam()
{
    GameObject *found[10];
    float v[3];
    float t;
    int x;
    objectFindObject("InnoruukB", found, 10);
    if (found[0] != 0) {
        t = icos((frameNm * 0x50) % 0x10000);
        curPitch = (int)(t * 1447.0f + 8725.0f);
        x = yaw;
        x += 0x21;
        yaw = x;
        v[0] = worldCameraPos.x + (found[0]->pos.x - worldCameraPos.x);
        v[1] = worldCameraPos.y + (found[0]->pos.y - worldCameraPos.y);
        v[2] = worldCameraPos.z + ((found[0]->pos.z + 131.0f) - worldCameraPos.z);
        BuildMatrix(v[0], v[1], v[2], 0);
        t = isin((frameNm * 0x51) % 0x10000) * 94.0f + 279.0f;
        v[0] = v[0] - t * worldCameraMatrix.m[2];
        v[1] = v[1] - t * worldCameraMatrix.m[5];
        v[2] = v[2] - t * worldCameraMatrix.m[8];
        BuildMatrix(v[0], v[1], v[2], 0);
    }
}

float evalHermite(float, float, float, float, float);
short lerpShortRot(short, short, float, float, float);

// Moves the dialog swoop n steps (negative runs it backwards); returns 1 when it was already at that end, else 0 with the
// eased progress in *out.
int Camera::AdvanceDialogSwoop(int n, float *out)
{
    float t, s;
    if (n > 0 && swoopTime == 1.0f)
        return 1;
    if (n < 0 && swoopTime == 0.0f)
        return 1;
    s = 1.0f / (float)n;
    swoopTime = swoopTime + (s - s * swoopEase * 0.75f);
    if (swoopTime > 1.0f)
        swoopTime = 1.0f;
    if (swoopTime < 0.0f)
        swoopTime = 0.0f;
    t = evalHermite(swoopTime, 0.0f, 1.0f, 0.0f, 0.0f);
    curPitch = lerpShortRot(swoopFromPitch, swoopToPitch, t * t * t, -1.0f, -1.0f);
    yaw = lerpShortRot(swoopFromYaw, swoopToYaw, t, -1.0f, -1.0f);
    BuildMatrix(swoopFrom.x + (swoopTo.x - swoopFrom.x) * t, swoopFrom.y + (swoopTo.y - swoopFrom.y) * t, swoopFrom.z + (swoopTo.z - swoopFrom.z) * t, 0);
    if (out)
        *out = t;
    return 0;
}

// Sets the zoom step distances, then starts in follow mode.
Camera::Camera()
{
    zoomSteps[0] = 100;
    zoomSteps[1] = 4000;
    zoomSteps[2] = 6000;
    zoomSteps[3] = 8000;
    zoomSteps[4] = 9000;
    zoomSteps[5] = 10000;
    SetMode(1);
    Reset(1, 1);
}

// Remembers the mode-independent view (angles, position, zoom) so Pop can bring it back.
void Camera::Push()
{
    savedYaw = GetYaw();
    savedPitch = GetPitch();
    savedPos[0] = worldCameraPos.x;
    savedPos[1] = worldCameraPos.y;
    savedPos[2] = worldCameraPos.z;
    savedZoom = GetZoomDistance();
    SetMode(0);
}

extern int gameNoDraw;
extern int gameControlPaused;
extern int coreLoading;
extern signed char hudNetWaiting;
extern signed char hudDisplayNetCamToggle;
int gameIsPaused();
int DLG_Active();
int playerLocalPlayerBusy();

// Decides whether the camera may be moved by the player (f60), then runs the camera of the current mode.
void Camera::Update()
{
    hudDisplayNetCamToggle = 0;
    if (gameIsPaused() || !world || gameNoDraw || coreLoading || hudNetWaiting || DLG_Active() || gameControlPaused
        || playerLocalPlayerBusy()) {
        f60 = 0;
    } else {
        f60 = 1;
    }
    int t = mode;
    if (t == 1 || f48 != 0) {
        doNormalCam();
        t = f48;
        if (t == 1 && mode != t) {
            f48 = 2;
        }
    } else {
        if ((unsigned)(t - 3) < 3U) {
            doDebugCam();
            return;
        }
        if (t == 2) {
            doInnorukCam();
        }
    }
}

// Writes the world camera position and matrix, the angles, two words, three floats and 0x60 bytes of state; returns the size.
int Camera::Save(char *p)
{
    char *out = p;
    unsigned char *src = (unsigned char *)hidden;
    int i, j, k;
    short h;
    *(float *)p = worldCameraPos.x, p += 4;
    *(float *)p = worldCameraPos.y, p += 4;
    *(float *)p = worldCameraPos.z, p += 4;
    for (i = 0, k = 0; i < 4; i++, k += 2) {
        float *q = worldCameraMatrix.m + (k + i);
        for (j = 3; j >= 0; j--) {
            *(float *)p = *q++, p += 4;
        }
    }
    h = yaw;
    *(short *)p = h; p += 2;
    h = curPitch;
    *(short *)p = h; p += 2;
    *(int *)p = zoomLevel, p += 4;
    *(int *)p = prevZoomLevel, p += 4;
    *(float *)p = zoomMag, p += 4;
    *(float *)p = fD4, p += 4;
    *(float *)p = zoomDist, p += 4;
    for (j = 0x5F; j >= 0; j--) {
        *p++ = *src++;
    }
    return p - out;
}

// Reads back what Save wrote; returns the size.
int Camera::Load(char *p)
{
    char *in = p;
    char *dst = (char *)hidden;
    Reset(1, 0);
    p += 4;
    worldCameraPos.x = *(float *)(p - 4);
    p += 4;
    worldCameraPos.y = *(float *)(p - 4);
    p += 4;
    worldCameraPos.z = *(float *)(p - 4);
    int i, k;
    for (i = 0, k = 0; i < 4; i++, k += 2) {
        float *q = worldCameraMatrix.m + (k + i);
        for (int j = 3; j >= 0; j--) {
            p += 4;
            *q++ = *(float *)(p - 4);
        }
    }
    int h;
    p += 2;
    h = *(short *)(p - 2);
    yaw = h;
    p += 2;
    h = *(short *)(p - 2);
    curPitch = h;
    p += 4;
    zoomLevel = *(int *)(p - 4);
    p += 4;
    prevZoomLevel = *(int *)(p - 4);
    p += 4;
    zoomMag = *(float *)(p - 4);
    p += 4;
    fD4 = *(float *)(p - 4);
    p += 4;
    float d = *(float *)(p - 4);
    float m = minF(1.0f, zoomMag);
    zoomDist = d;
    fD8 = 1.0f - (d - levelDist[0]) / (levelDist[2] - levelDist[0]);
    fFC = levelOther[prevZoomLevel] + (levelOther[zoomLevel] - levelOther[prevZoomLevel]) * m;
    for (int n = 0; n < 96; n++) {
        p++;
        int c = *(signed char *)(p - 1);
        *dst++ = c;
    }
    return p - in;
}

// Goes back to the mode, angles, position and zoom that were saved.
void Camera::Pop()
{
    SetMode(1);
    SetYaw(savedYaw);
    SetPitch(savedPitch);
    BuildMatrix(savedPos[0], savedPos[1], savedPos[2], 0);
    SetZoomDistance(savedZoom);
}

// Clamps the zoom to 0..1; 1 when it had to.
int Camera::clampZoomMag()
{
    float x = zoomMag;
    if (x > 1.0f) {
        zoomMag = 1.0f;
        return 1;
    }
    if (x < 0.0f) {
        zoomMag = 0.0f;
        return 1;
    }
    return 0;
}

// Limits a per-frame step: x and y to +-3, z to +-1.
void Camera::enforceMaxSpeed(Point3 *v)
{
    float x = v->x;
    if (x > 3.0f)
        v->x = 3.0f;
    else if (x < -3.0f)
        v->x = -3.0f;
    x = v->y;
    if (x > 3.0f)
        v->y = 3.0f;
    else if (x < -3.0f)
        v->y = -3.0f;
    x = v->z;
    if (x > 1.0f)
        v->z = 1.0f;
    else if (x < -1.0f)
        v->z = -1.0f;
}

extern int nmPlayersAlive;
extern int playersAlive[4];
extern int nmPlayers;
void coreStartSwitchScene(int scene);
extern "C" void *memset(void *, int, __SIZE_TYPE__);

// Puts the camera back to its defaults: a = 1 also resets the distances and pitches of the zoom levels, b = 1 the
// network camera and zoom level.
void Camera::Reset(int a, int b)
{
    if (a != 0) {
        levelPitch[0] = 8000;
        levelPitch[1] = 10000;
        levelPitch[2] = 13000;
        levelDist[0] = 170.0f;
        levelDist[1] = 420.0f;
        levelDist[2] = 500.0f;
        levelOther[0] = 90.0f;
        levelOther[1] = 60.0f;
        levelOther[2] = 60.0f;
        maxRise[0] = 150.0f;
        maxRise[1] = 40.0f;
        maxRise[2] = 20.0f;
        maxFall[0] = -20.0f;
        maxFall[1] = -25.0f;
        maxFall[2] = -25.0f;
        maxHeight = -1.0f;
        f50 = 0;
    }
    float zoom = 1.0f;
    if (b != 0) {
        prevZoomLevel = 0;
        zoomLevel = 1;
        netCamPlayer = -1;
    }
    targetYaw = -0x2000;
    f44 = -1;
    fA0 = 0;
    f5C = 1;
    pitch = levelPitch[zoomLevel];
    noTargetUpdates = 0;
    cutWasActive = 0;
    zoomMag = zoom;
    f38 = 0;
    f4C = 0;
    f9C = fCC = fD4 = fD0 = playerScale = f98 = fA0;
    if (nmPlayersAlive <= 0)
        f16E = nmPlayers;
    else
        f16E = nmPlayersAlive;
    memset(hidden, 0, sizeof(hidden));
    SetYaw(-0x2000);
    SetPitch(levelPitch[zoomLevel]);
    SetZoomDistance(levelDist[zoomLevel]);
    BuildMatrix(0, 0, 0, 0);
    f48 = 1;
}

// Switches the camera to the next (dir > 0) or previous player alive, wrapping around.
void Camera::ChangeNetCam(int dir)
{
    int n = nmPlayersAlive;
    int cur = netCamPlayer;
    int i;
    for (i = 0; i < nmPlayersAlive; i++)
        if (netCamPlayer == playersAlive[i])
            break;
    int idx = i != n ? i : 0;
    idx += dir;
    if (dir > 0 && idx >= n) {
        idx = 0;
    } else if (dir < 0 && idx < 0) {
        idx = n - 1;
    }
    netCamPlayer = playersAlive[idx];
    if (netCamPlayer != cur) {
        Reset(0, 0);
        coreStartSwitchScene(10);
    }
}

// Sets the camera distance and derives the zoom blend (fD8) and the blended value (fFC) from it.
void Camera::SetZoomDistance(float d)
{
    float m = minF(1.0f, zoomMag);
    zoomDist = d;
    fD8 = 1.0f - (d - levelDist[0]) / (levelDist[2] - levelDist[0]);
    fFC = levelOther[prevZoomLevel] + (levelOther[zoomLevel] - levelOther[prevZoomLevel]) * m;
}

// Puts the zoom at level 1 with no blending left.
void Camera::DisableZooming()
{
    f50 = 1;
    prevZoomLevel = zoomLevel;
    zoomLevel = 1;
    zoomMag = 1.0f;
    fA0 = 1.0f;
    float d = levelDist[prevZoomLevel] + (levelDist[zoomLevel] - levelDist[prevZoomLevel]);
    float m = minF(1.0f, zoomMag);
    zoomDist = d;
    fD8 = 1.0f - (d - levelDist[0]) / (levelDist[2] - levelDist[0]);
    fFC = levelOther[prevZoomLevel] + (levelOther[zoomLevel] - levelOther[prevZoomLevel]) * m;
}

// Sets the distance of one zoom level; when it is the current one the zoom follows.
void Camera::SetDistanceAtLevel(int level, float d)
{
    levelDist[level] = d;
    if (level == zoomLevel) {
        float m = minF(1.0f, zoomMag);
        zoomDist = d;
        fD8 = 1.0f - (d - levelDist[0]) / (levelDist[2] - levelDist[0]);
        fFC = levelOther[prevZoomLevel] + (levelOther[level] - levelOther[prevZoomLevel]) * m;
    }
}

static inline int clamp(int x, int lo, int hi)
{
    int v = x < lo ? lo : x;
    return v < hi ? v : hi;
}

static inline int round(float f)
{
    return (int)(f >= 0.0f ? f + 0.5f : f - 0.5f);
}

static inline double dabs(double d)
{
    if (d < 0.0)
        d = -d;
    return d;
}

extern struct pad pad[];
extern int levelFlags;
int fastestRotDirection(short a, short b, int *c);

void Camera::checkYawReset()
{
    if (!(levelFlags & 0x02000000) && f160 == 0 && f64 == 0 && f38 == 0) {
        if ((pad[f40].pressed & 0x200) && pad[f40].leftX * pad[f40].leftX + pad[f40].leftY * pad[f40].leftY < 0.032f) {
            if (player[f40].creature)
                targetYaw = 0x4000 - player[f40].creature->heading;
            else if (netCamPlayer >= 0 && player[netCamPlayer].creature)
                targetYaw = 0x4000 - player[netCamPlayer].creature->heading;
            else
                targetYaw = -0x2000;
            f38 = fastestRotDirection(yaw, targetYaw, 0);
        }
    }
}

extern int localNmPlayersAlive;
extern int localPlayersAlive[];

#ifndef FAYDARK_PC
extern "C" float sqrtf(float);
#endif
extern float gameCameraShake;
extern unsigned int eRandState;
void matIdent(Matrix34 *m);
void matRot(Matrix34 *m, int axis, short ang);
int gameIsPaused();
int DLG_Active();
void worldSetViewMatricies(Point3 *eye, Matrix34 *m);

static inline void normalize(Point3 *v)
{
    float inv = 1.0f / sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    v->x *= inv;
    v->y *= inv;
    v->z *= inv;
}

static inline float randomFraction()
{
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    return (int)(eRandState >> 16) * (1.0f / 65536.0f);
}

// Builds the view matrix (from the camera angles, or looking along dir) and adds the shake before handing it to the world.
void Camera::BuildMatrix(float x, float y, float z, Point3 *dir)
{
    Matrix34 m;
    Point3 eye;
    Point3 up;
    Point3 right;
    Point3 above;
    Point3 front;
    set(&eye, x, y, z);
    if (dir) {
        set(&up, 0.0f, 0.0f, 1.0f);
        front.x = dir->x;
        front.y = dir->y;
        front.z = dir->z;
        cross(&right, &front, &up);
        normalize(&right);
        cross(&above, &front, &right);
        normalize(&above);
        matIdent(&m);
        m.m[0] = right.x;
        m.m[3] = right.y;
        m.m[6] = right.z;
        m.m[1] = above.x;
        m.m[4] = above.y;
        m.m[7] = above.z;
        m.m[2] = front.x;
        m.m[5] = front.y;
        m.m[8] = front.z;
    } else {
        matIdent(&m);
        matRot(&m, 0, curPitch + 0x3FD3);
        matRot(&m, 2, yaw);
    }
    if (gameCameraShake > 0.0f && (!gameIsPaused() || DLG_Active())) {
        float shake = gameCameraShake;
        gameCameraShake -= 0.5f;
        eye.x += (randomFraction() - 0.5f) * 2.0f * shake;
        eye.y += (randomFraction() - 0.5f) * 2.0f * shake;
        eye.z += (randomFraction() - 0.5f) * shake;
    }
    worldSetViewMatricies(&eye, &m);
}

// Picks the local player whose pad is in use: the camera's own pad while its sticks are idle, else the most active one.
int Camera::determineBestController()
{
    int n = localNmPlayersAlive;
    int i;
    for (i = 0; i < n; i++) {
        if (localPlayersAlive[i] == f44) {
            if (dabs(pad[f44].rightX) >= 0.5 || dabs(pad[f44].rightY) >= 0.9f || (pad[f44].pressed & 0x400))
                return f44;
        }
    }
    float best = 0.0f;
    int ret = localPlayersAlive[0];
    for (i = 0; i < n; i++) {
        int id = localPlayersAlive[i];
        float score = dabs(pad[id].rightX) + dabs(pad[id].rightY);
        if (pad[id].pressed & 0x400)
            score += 0.5f;
        if (best < score) {
            ret = id;
            best = score;
        }
    }
    return ret;
}

extern int gameControlPaused;
extern int automapButton[4];
extern int fadeTimer[4][7];
extern int fadeIconY[4][7];
int hudGetFadeIconPos(int p, int which);
void engineSetBlur(int v);
float evalHermite(float t, float p0, float p1, float m0, float m1);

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

// Exact with inline `min.s`/`max.s`: retail has the constant first (0x26e3a4, 0x26e3ac, 0x26e434, 0x26e534, 0x26e610), where C++ (?:, if, <?)
// puts it second. The helper of Camera::DisableZooming. See tools/fakematch_exceptions.txt.
// Steps the zoom blend toward the zoom level chosen with the stick, or toward the dialog zoom.
void Camera::doUserZoom()
{
    int p = f40;
    float d;
    int stick = dabs(pad[p].rightY) > 0.9f;
    if (f50) {
        if (stick) {
            fadeTimer[p][0] = 0x78;
            fadeIconY[f40][0] = hudGetFadeIconPos(f40, 0);
        }
    } else if (f160) {
        if (gameControlPaused && !cutWasActive && !f48)
            return;
        zoomLevel = 1;
        prevZoomLevel = 2;
        float v = 1.0f - minF(1.0f, maxF(0.0f, fD4 - 0.1f) * 2.0f);
        if (f48 || cutWasActive)
            zoomMag = v;
        else
            zoomMag = zoomMag + (v - zoomMag) * 0.05f;
        settledMag = zoomMag;
        d = levelDist[prevZoomLevel] + (levelDist[zoomLevel] - levelDist[prevZoomLevel]) * zoomMag;
        float m = minF(1.0f, zoomMag);
        zoomDist = d;
        fD8 = 1.0f - (d - levelDist[0]) / (levelDist[2] - levelDist[0]);
        fFC = levelOther[prevZoomLevel] + (levelOther[zoomLevel] - levelOther[prevZoomLevel]) * m;
        if (stick) {
            fadeTimer[p][0] = 0x78;
            fadeIconY[f40][0] = hudGetFadeIconPos(f40, 0);
        }
    } else if (f9C != 0.0f) {
        if (zoomMag == 0.0f)
            engineSetBlur(100);
        fA0 += f9C;
        float h = evalHermite(fA0, 0.0f, 1.0f, 0.5f, 0.5f);
        zoomMag = h;
        settledMag = h;
        if (clampZoomMag())
            f9C = 0.0f;
        d = levelDist[prevZoomLevel] + (levelDist[zoomLevel] - levelDist[prevZoomLevel]) * zoomMag;
        float m = minF(1.0f, zoomMag);
        zoomDist = d;
        fD8 = 1.0f - (d - levelDist[0]) / (levelDist[2] - levelDist[0]);
        fFC = levelOther[prevZoomLevel] + (levelOther[zoomLevel] - levelOther[prevZoomLevel]) * m;
    } else if (f60) {
        if (!(pad[p].buttons & automapButton[p])) {
            if (playerScale != 0.0f) {
                float a = settledMag;
                zoomMag = a + (1.0f - a) * (1.0f - playerScale);
                d = levelDist[prevZoomLevel] + (levelDist[zoomLevel] - levelDist[prevZoomLevel]) * zoomMag;
                float m = minF(1.0f, zoomMag);
                zoomDist = d;
                fD8 = 1.0f - (d - levelDist[0]) / (levelDist[2] - levelDist[0]);
                fFC = levelOther[prevZoomLevel] + (levelOther[zoomLevel] - levelOther[prevZoomLevel]) * m;
            }
            if (stick && f5C) {
                if (zoomLevel < 2 && pad[p].rightY > 0.9f) {
                    f9C = 0.04f;
                    zoomMag = 0.0f;
                    prevZoomLevel = zoomLevel;
                    fA0 = 0.0f;
                    zoomLevel++;
                } else if (zoomLevel != 0 && pad[f40].rightY < -0.9f) {
                    f9C = 0.04f;
                    zoomMag = 0.0f;
                    fA0 = 0.0f;
                    prevZoomLevel = zoomLevel;
                    zoomLevel--;
                } else {
                    fadeTimer[p][0] = 0x78;
                    fadeIconY[f40][0] = hudGetFadeIconPos(f40, 0);
                }
            }
        }
    }
    f5C = !stick;
}

extern "C" int sscanf(const char *, const char *, ...);
extern "C" char *strstr(const char *, const char *);
extern Camera *gameCam;
extern float worldWaterBumpAmount, worldWaterBumpRadius, worldWaterWavyness, worldWaterWavyness2;
extern int worldWaterBumpTimer, worldWaterColor, worldWaterColor2, worldWaterAlpha, worldWaterAlpha2;
void fxUpdateDust(int, int, int, int, int, int, int, int);

void cvProcess(char **lines)
{
    int a, b, c, d, e;
    float fl;
    int f, g, h, i, j, k, l, m;
    int n = 0;
    if (lines == 0) return;
    while (lines[n]) {
        if (strstr(lines[n], "camMaxHeight")) {
            sscanf(lines[n], "camMaxHeight=%f", &fl);
            gameCam->SetMaxHeight(fl);
        } else if (strstr(lines[n], "dimLevel")) {
            sscanf(lines[n], "dimLevel=%d", &a);
            if (a == 2) levelFlags |= 0x20000000;
            else if (a == 1) levelFlags |= 0x04000000;
        } else if (strstr(lines[n], "dustColor")) {
            if (sscanf(lines[n], "dustColor=%d,%d,%d,%d,%d,%d,%d,%d\n", &f, &g, &h, &i, &j, &k, &l, &m) == 8) fxUpdateDust(f, g, h, i, j, k, l, m);
        } else if (strstr(lines[n], "noFight")) {
            sscanf(lines[n], "noFight=%d", &a);
            if (a != 0) levelFlags |= 0x10000000;
        } else if (strstr(lines[n], "camPitch")) {
            sscanf(lines[n], "camPitch%d=%d\n", &a, &b);
            gameCam->SetPitchAtLevel(a - 1, b);
        } else if (strstr(lines[n], "camDisableZoom")) {
            gameCam->DisableZooming();
        } else if (strstr(lines[n], "camZoom")) {
            sscanf(lines[n], "camZoom%d=%d\n", &a, &b);
            gameCam->SetDistanceAtLevel(a - 1, (float)b);
        } else if (strstr(lines[n], "waterColor2")) {
            sscanf(lines[n], "waterColor2=%d,%d,%d,%d\n", &c, &d, &e, &worldWaterAlpha2);
            worldWaterColor2 = c | (d << 8) | (e << 16);
        } else if (strstr(lines[n], "waterColor")) {
            sscanf(lines[n], "waterColor=%d,%d,%d,%d\n", &c, &d, &e, &worldWaterAlpha);
            worldWaterColor = c | (d << 8) | (e << 16);
        } else if (strstr(lines[n], "waterBumpAmount")) {
            sscanf(lines[n], "waterBumpAmount=%f\n", &worldWaterBumpAmount);
        } else if (strstr(lines[n], "waterBumpRadius")) {
            sscanf(lines[n], "waterBumpRadius=%f\n", &worldWaterBumpRadius);
        } else if (strstr(lines[n], "waterBumpTimer")) {
            sscanf(lines[n], "waterBumpTimer=%d\n", &worldWaterBumpTimer);
        } else if (strstr(lines[n], "waterWavyness2")) {
            sscanf(lines[n], "waterWavyness2=%f\n", &worldWaterWavyness2);
            worldWaterWavyness2 = worldWaterWavyness2 * 0.0234375f;
        } else if (strstr(lines[n], "waterWavyness")) {
            sscanf(lines[n], "waterWavyness=%f\n", &worldWaterWavyness);
            worldWaterWavyness = worldWaterWavyness * 0.0234375f;
        }
        n++;
    }
}

// Free camera driven by the first pad: the left stick moves, the right stick turns; mode 3 moves on the ground plane,
// modes 4 and 5 move along the view. Pressing the two buttons together returns to following the players.
void Camera::doDebugCam()
{
    Point3 move;
    if ((pad[0].pressed & 0x200) && (pad[0].buttons & 0x400)) {
        f38 = 0;
        f3C = 0;
        f98 = 0.0f;
        mode = 1;
        return;
    }
    if (mode == 3) {
        yaw = round(yaw + pad[0].rightX * 400.0f);
        curPitch = round(curPitch + pad[0].rightY * 400.0f);
        if (!(pad[0].buttons & 0x400)) {
            Point3 ahead;
            Point3 right;
            set(&ahead, worldCameraMatrix.m[2], worldCameraMatrix.m[5], 0.0f);
            normalize(&ahead);
            set(&right, worldCameraMatrix.m[0], worldCameraMatrix.m[3], 0.0f);
            normalize(&right);
            float dx = pad[0].leftX;
            float dy = -pad[0].leftY;
            move = right * dx * 10.0f + ahead * dy * 10.0f;
        } else {
            move = Point3(0.0f, 0.0f, pad[0].leftY * -10.0f);
        }
    } else {
        if (mode == 4) {
            curPitch = round(curPitch + -pad[0].rightY * 180.0f * 0.75f);
            yaw = round(yaw + pad[0].rightX * 180.0f);
        } else {
            curPitch = round(curPitch + pad[0].rightY * 180.0f);
            yaw = round(yaw + pad[0].rightX * 180.0f * 1.25f);
        }
        float dy = -pad[0].leftY;
        float dx = pad[0].leftX * 12.0f;
        move.x = worldCameraMatrix.m[2] * dy * 12.0f + worldCameraMatrix.m[0] * 0.5f * dx;
        move.y = worldCameraMatrix.m[5] * dy * 12.0f + worldCameraMatrix.m[3] * 0.5f * dx;
        move.z = worldCameraMatrix.m[8] * dy * 12.0f + worldCameraMatrix.m[6] * 0.5f * dx;
    }
    BuildMatrix(worldCameraPos.x + move.x, worldCameraPos.y + move.y, worldCameraPos.z + move.z, 0);
}

// Exact with inline `min.s`: retail has the constant first (0x26f358, 0x26f3a0, 0x26f3d0), where C++ (?:, if,
// <?) puts it second. The same helper as in the matched functions of this file. See tools/fakematch_exceptions.txt.
extern char netNetworkMode;
extern char MC_SavingOrLoading;
struct DeathTimer {
    short frames;
};
extern DeathTimer gameDeathTimerSingle[4];
int netPlayerIsLocal(int);

// Works out the point the camera looks at (out) from the players: one follow target, the cutscene object, or the middle of
// all local players; with several players it also sets the spread (fCC, fD0, fD4) the zoom uses. Returns 0 when there is
// nobody to follow.
int Camera::obtainTarget(Point3 *out)
{
    Point3 back;
    Point3 middle;
    Point3 p[6];
    int i;
    for (i = 0; i < nmPlayers; i++) {
        if (netPlayerIsLocal(i) && player[i].hp != 0.0f && player[i].creature)
            break;
    }
    if (localNmPlayersAlive == 0) {
        if (!netNetworkMode)
            return 0;
        if ((nmPlayersAlive || gameDeathTimerSingle[netCamPlayer].frames) && player[netCamPlayer].creature) {
            hudDisplayNetCamToggle = 1;
            out->x = player[netCamPlayer].creature->pos.x;
            out->y = player[netCamPlayer].creature->pos.y;
            out->z = player[netCamPlayer].creature->pos.z + fFC;
        }
        return 1;
    }
    netCamPlayer = i;
    if (f64) {
        GameObject *obj = (GameObject *)((Player *)player[playersAlive[0]].creature)->vehicle;
        out->x = obj->pos.x;
        out->y = obj->pos.y;
        out->z = obj->pos.z;
        back.x = -worldCameraMatrix.m[1];
        back.y = -worldCameraMatrix.m[4];
        back.z = -worldCameraMatrix.m[7];
        back *= zoomDist * 0.125f;
        *out += back;
        return 1;
    }
    if (nmPlayers && (f48 == 0 || MC_SavingOrLoading)) {
        float farthest = -100000.0f;
        float nearest = 100000.0f;
        for (i = 0; i < localNmPlayersAlive; i++) {
            matTransform(&p[i], &worldCameraMatrix, &player[localPlayersAlive[i]].creature->pos);
            p[i].x /= p[i].z;
            p[i].y /= p[i].z;
            if (p[i].z < nearest)
                nearest = p[i].z;
            if (p[i].z > farthest)
                farthest = p[i].z;
        }
        int minX, minY, maxX, maxY;
        minX = minY = maxX = maxY = 0;
        for (i = 1; i < localNmPlayersAlive; i++) {
            if (p[minX].x > p[i].x)
                minX = i;
            if (p[minY].y > p[i].y)
                minY = i;
            if (p[maxX].x < p[i].x)
                maxX = i;
            if (p[maxY].y < p[i].y)
                maxY = i;
        }
        float depth = (farthest + nearest) * 0.5f;
        middle.z = depth;
        middle.x = (p[minX].x + p[maxX].x) * 0.5f * depth;
        middle.y = (p[minY].y + p[maxY].y) * 0.5f * depth;
        fCC = minF(1.0f, dabs(p[minX].x - p[maxX].x));
        fD0 = minF(1.0f, dabs(p[minY].y - p[maxY].y));
        fD4 = minF(1.0f, sqrtf(fCC * fCC + fD0 * fD0));
        matUntransform34Vec(out, &worldCameraMatrix, &middle);
        *out += worldCameraPos;
        out->z += fFC;
    } else {
        out->x = out->y = out->z = 0.0f;
        for (int j = 0; j < localNmPlayersAlive; j++) {
            out->x += player[localPlayersAlive[j]].creature->pos.x;
            out->y += player[localPlayersAlive[j]].creature->pos.y;
            out->z += player[localPlayersAlive[j]].creature->pos.z;
        }
        out->x /= localNmPlayersAlive;
        out->y /= localNmPlayersAlive;
        out->z /= localNmPlayersAlive;
        out->z += fFC;
    }
    return 1;
}

extern int gamePlayersPresent;
float rayHit(Point3 *, Point3 *, Point3 *, Point3 *);

// The usual per-frame camera: eases towards the target (or snaps on a reset), lets the user zoom, turn and pitch, builds the
// matrix, then pulls the camera in when something is between it and the target.
void Camera::doNormalCam()
{
    Point3 d;
    Point3 eye;
#ifdef FAYDARK_PC
    extern bool (*host_view)(float *eye, float *toward);        // port/platform/host.cpp: a view that is not the player's
    if (host_view && !nmPlayers) {          // nobody plays: behind the start screen
        Point3 toward;
        if (host_view(&eye.x, &toward.x)) {
            pos = eye;
            BuildMatrix(eye.x, eye.y, eye.z, &toward);
        }
        f48 = 0;
        return;
    }
#endif
    f160 = localNmPlayersAlive >= 2;
    f64 = 0;
    if (localNmPlayersAlive && ((Player *)player[localPlayersAlive[0]].creature)->vehicle) {
        int i;
        i = 1;
        while (i < nmPlayersAlive) {
            if (((Player *)player[playersAlive[i]].creature)->vehicle != ((Player *)player[playersAlive[0]].creature)->vehicle)
                break;
            i++;
        }
        if (i == nmPlayersAlive)
            f64 = 1;
    }
    if (!gamePlayersPresent) {
        f48 = 0;
        return;
    }
    if (noTargetUpdates == 0 && !obtainTarget(&target))
        return;
    if (noTargetUpdates > 0)
        noTargetUpdates--;
    if (f60 && localNmPlayersAlive != f16E && !netNetworkMode) {
        playerCountChanged();
        f16E = localNmPlayersAlive;
    }
    if (!f48 && playerScale != 0.0f) {
        playerScale -= playerScale * 0.05f * (60.0f * (1.0f / 60.0f));
        if (playerScale < 0.02f)
            playerScale = 0.0f;
    }
    if (f48 || cutWasActive) {
        pos = target;
        doUserZoom();
    } else {
        float k = 0.99998298f;
        float kz = 0.0599879995f;
        if (f9C != 0.0f)
            kz = 0.29994f;
        d.x = (target.x - pos.x) * k * (1.0f - playerScale);
        d.y = (target.y - pos.y) * k * (1.0f - playerScale);
        d.z = (target.z - pos.z) * kz * (1.0f - playerScale);
        if (f160 && !f64 && playerScale == 0.0f) {
            Point3 right;
            Point3 up;
            Point3 front;
            right.x = worldCameraMatrix.m[0];
            right.y = worldCameraMatrix.m[3];
            right.z = worldCameraMatrix.m[6];
            up.x = -worldCameraMatrix.m[1];
            up.y = -worldCameraMatrix.m[4];
            up.z = -worldCameraMatrix.m[7];
            front.x = -worldCameraMatrix.m[2];
            front.y = -worldCameraMatrix.m[5];
            front.z = -worldCameraMatrix.m[8];
            float kr = maxF(0.0f, 0.9f - fCC) * maxF(0.0f, 0.7f - fD0);
            float ku = kr;
            Point3 a;
            Point3 b;
            Point3 c;
            Point3 spare1;              // retail's frame has room for two more here (sp+128..159) that nothing uses
            Point3 spare2;
            scaled(&a, &right, dot(right, d) * kr);
            scaled(&b, &up, dot(up, d) * ku);
            scaled(&c, &front, dot(front, d) * minF(kr, ku));
            d.x = a.x + b.x + c.x;
            d.y = a.y + b.y + c.y;
            d.z = a.z + b.z + c.z;
            enforceMaxSpeed(&d);
        }
        pos += d;
        f44 = f40;
        f40 = determineBestController();
        if (f60) {
            checkYawReset();
            doUserZoom();
            doUserYaw();
            doAutoPitch();
        }
    }
    BuildMatrix(worldCameraPos.x, worldCameraPos.y, worldCameraPos.z, 0);
    float dist;
#ifdef FAYDARK_PC
    extern float host_camera;           // port/platform/host.cpp: the player's choice
    const float zoomDist = this->zoomDist * host_camera;
#endif
    if (maxHeight != -1.0f) {
        Point3 up;
        Point3 down;
        Point3 dir;
        set(&up, 0.0f, 0.0f, maxHeight);
        set(&down, 0.0f, 0.0f, -1.0f);
        set(&dir, -worldCameraMatrix.m[2], -worldCameraMatrix.m[5], -worldCameraMatrix.m[8]);
        dist = minF(rayHit(&pos, &dir, &up, &down), zoomDist);
    } else {
        dist = zoomDist;
    }
#ifdef FAYDARK_PC
    const float pulled = dist - minF(dist, this->zoomDist);
#endif
    eye.x = pos.x - dist * worldCameraMatrix.m[2];
    eye.y = pos.y - dist * worldCameraMatrix.m[5];
    eye.z = pos.z - dist * worldCameraMatrix.m[8];
    BuildMatrix(eye.x, eye.y, eye.z, 0);
#ifdef FAYDARK_PC
    extern float cameraPulled;          // main/worldInitWorld
    cameraPulled = pulled;
#endif
    if (f48)
        doAutoPitch();
    f48 = 0;
    if (cutWasActive)
        cutWasActive--;
#ifdef FAYDARK_PC
    Point3 toward;
    if (host_view && host_view(&eye.x, &toward.x)) {
        pos = eye;
        BuildMatrix(eye.x, eye.y, eye.z, &toward);
    }
#endif
}

// NONMATCHING: draft; the choice of side when several players stand around the speaker only handles the generic case (first
// free slot of the three), not the special cases that use distanceToPlane.
float distanceToPlane(Point3 *, Point3 *, Point3 *);

static inline float distance(const Point3 *a, const Point3 *b)
{
    float x = a->x - b->x;
    float y = a->y - b->y;
    float z = a->z - b->z;
    return sqrtf(x * x + y * y + z * z);
}

// Starts the camera swoop towards an object in dialog: places the end point beside it (on the side with nobody standing when
// flip is set), using the optional "dialogOffset" tag, and records where the swoop starts from.
void Camera::StartDialogSwoop(GameObject *obj, int flip)
{
    GameObject *o = obj;
    Point3 dir;
    Point3 d;
    Point3 from;
    Point3 to;
    Point3 up(0.0f, 0.0f, 1.0f);
    Point3 side;
    int ahead, height, pitchOffset, sideways;
    int turn;
    char *tag = obj->findTagString("dialogOffset", 0);
    if (tag) {
        sscanf(tag, "%d,%d,%d,%d", &ahead, &height, &sideways, &pitchOffset);
    } else {
        pitchOffset = 0;
        ahead = 0;
        height = 0;
#ifdef FAYDARK_PC
        sideways = 0;           // the original leaves it out
#endif
    }
    if (flip) {
        int i;
        int blocked[3];
        dir.x = icos(o->heading + 0x4000);
        dir.y = isin(o->heading + 0x41C2);
        dir.z = 0.0f;
        blocked[0] = blocked[1] = blocked[2] = 0;
        for (i = 0; i < nmPlayersAlive; i++) {
            Creature *c = player[playersAlive[i]].creature;
            if (distance(&c->pos, &o->pos) < 80.0f) {
                d.x = c->pos.x - o->pos.x;
                d.y = c->pos.y - o->pos.y;
                d.z = 0.0f;
                normalize(&d);
                float s = dot(d, dir);
                if (s < -0.2f)
                    blocked[2] = 1;
                else if (s > 0.2f)
                    blocked[0] = 1;
                else
                    blocked[1] = 1;
            }
        }
        if (!blocked[0] && !blocked[1] && !blocked[2]) {
            i = 1;
        } else if (blocked[1] && !blocked[0] && !blocked[2]) {
            if (distanceToPlane(&o->pos, &dir, &worldCameraPos) < 0.0f)
                i = 2;
            else
                i = 0;
        } else if (blocked[0] && !blocked[2]) {
            i = 2;
        } else if (blocked[2] && !blocked[0]) {
            i = 0;
        } else {
            for (i = 0; i < 3; i++)
                if (!blocked[i])
                    break;
            if (i == 3)
                i = 1;
        }
        turn = (i - 1) * -6000;
    } else {
        turn = 0;
    }
    dir.x = icos(o->heading + turn);
    dir.y = isin(o->heading + turn);
    dir.z = 0.0f;
    normalize(&dir);
    cross(&side, &up, &dir);
    normalize(&dir);
    swoopTo.x = o->pos.x + dir.x * (ahead + 80);
    swoopTo.y = o->pos.y + dir.y * (ahead + 80);
    swoopTo.z = o->pos.z + (height + 70);
    swoopTo.x += side.x * sideways;
    swoopTo.y += side.y * sideways;
    swoopTo.z += side.z * sideways;
    swoopToYaw = -(o->heading + turn + 0x4000);
    swoopToPitch = pitchOffset + 4000;
    swoopFrom = worldCameraPos;
    int fromPitch = curPitch;
    int fromYaw = yaw;
    swoopFromPitch = fromPitch;
    swoopFromYaw = fromYaw;
    from.x = icos(swoopFromYaw);
    from.y = isin(swoopFromYaw);
    to.x = icos(swoopToYaw);
    to.y = isin(swoopToYaw);
    from.z = to.z = 0.0f;
    normalize(&from);
    normalize(&to);
    swoopEase = 1.0f - (dot(from, to) + 1.0f) * 0.5f;
    if (distance(&swoopFrom, &swoopTo) > 354.0f)
        swoopEase = 0.85f;
    swoopTime = 0.0f;
}

// Exact with inline `min.s`/`max.s` (0x26E118, 0x26E11C, 0x26E168, 0x26E174, 0x26E1E8, 0x26E1F4, 0x26E224), as the function of the zoom above.
// The goto: with any kind of loop the compiler takes the 0.0 out of it; retail loads it inside from d.z (0x26DCA8) and copies it for the test behind (0x26DCD0).
struct _worldHeader;
void matIdent(Matrix33 *m);
void matRot(Matrix33 *m, int axis, short ang);
float worldHitscan(_worldHeader *w, Point3 from, Point3 to, float dist, int flags);

static inline int higher(int a, int b)
{
    return b < a ? a : b;
}

// round for an angle: each sign has a return of its own (the conversion to short stands in both, 0x26E010 and 0x26E02C).
static inline short roundAngle(float f)
{
    if (f >= 0.0f)
        return (short)(f + 0.5f);
    return (short)(f - 0.5f);
}

void Camera::doAutoPitch()
{
    int ids[4];
    int n;
    int i;
    if (netNetworkMode && nmPlayersAlive) {
        if (localNmPlayersAlive) {
            n = localNmPlayersAlive;
            for (i = 0; i < localNmPlayersAlive; i++)
                ids[i] = localPlayersAlive[i];
        } else {
            if (netCamPlayer == -1)
                return;
            ids[0] = netCamPlayer;
            n = 1;
        }
    } else {
        if (localNmPlayersAlive == 0)
            return;
        n = localNmPlayersAlive;
        for (i = 0; i < n; i++)
            ids[i] = localPlayersAlive[i];
    }
    float ring;
    int span;
    if (f160) {
        ring = 12000.0f;
        span = n * 4;
    } else {
        ring = fD8 * 6000.0f + 4000.0f;
        span = n * 4;
    }
again:
    {
        int k = f4C % span / 4;
        PlayerGold *pl = &player[ids[k]];
        if (!pl->creature)
            return;
        Point3 c = pl->creature->pos;
        Point3 to;
        Point3 d;
        Point3 up;
        Point3 from;
        Matrix33 m;
        if (f160) {
            d.x = worldCameraPos.x - c.x;
            d.y = worldCameraPos.y - c.y;
        } else {
            d.x = worldCameraPos.x - target.x;
            d.y = worldCameraPos.y - target.y;
        }
        d.z = 0.0f;
        normalize(&d);
        int j = f4C % 4;
        set(&up, 0.0f, -1.0f, 0.0f);
        set(&from, c.x, c.y, c.z + 40.0f);
        short dir = iatan2(d.x, d.y) + (int)(ring * 0.5f) - (int)(j * (ring * 0.25f));
        for (i = 1; i < 6; i++) {
            matIdent(&m);
            matRot(&m, 0, zoomSteps[i] + 0x3FD3);
            matRot(&m, 2, dir);
            matUntransform(&to, &m, &up);
            hidden[ids[k]][j][i] = worldHitscan((_worldHeader *)world, from, to, levelDist[1], 0) > 0.0f;
        }
        f4C++;
    }
    if ((f48 || cutWasActive) && f4C < span)
        goto again;

    int first = 6;
    for (int k = 0; k < n; k++)
        for (i = 0; i < 4; i++)
            for (int s = 5; s > 0; s--)
                if (hidden[ids[k]][i][s] && s < first)
                    first = s;

    short now;
    if (f9C != 0.0f) {
        f98 = 0.0f;
        now = (short)(pitch + (higher(clearPitch, levelPitch[zoomLevel]) - pitch) * zoomMag);
    } else {
        int lim;
        if (f160)
            lim = higher(0, first - 2);
        else
            lim = higher(0, first - 1);
        clearPitch = 0x3FFF - zoomSteps[lim];
        short want = roundAngle(higher(clearPitch, levelPitch[zoomLevel]));
        now = curPitch;
        if (f48) {
            f98 = 0.0f;
            now = want;
        } else if (f160) {
            if (now < want)
                f98 += (want - now) * 0.001 * (60.0f * (1.0f / 60.0f));
            else if (now > want)
                f98 += (want - now) * 0.001f * (60.0f * (1.0f / 60.0f));
            f98 = f98 * 0.95f * (1.0f - fD4 * fD4 * fD4);
            f98 = minF(35.0f, f98);
            f98 = maxF(-15.0f, f98);
        } else {
            if (now < want)
            {
                float rate = (fD8 * 0.008f + 0.002f) * maxF(0.0f, minF(1.0f, want * (1.0f / 16000.0f)));
                f98 += (want - now) * (60.0f * (1.0f / 60.0f)) * rate;
            }
            else if (now > want)
                f98 += (want - now) * 0.001f * (60.0f * (1.0f / 60.0f));
            f98 *= 0.92f;
            f98 = minF(maxRise[zoomLevel], f98);
            f98 = maxF(maxFall[zoomLevel], f98);
        }
        if (f98 > 0.0f)
            f98 = minF((0x3FFF - now) * 0.05f, f98);
        now += (int)(f98 * (60.0f * (1.0f / 60.0f)));
        pitch = now;
    }
    curPitch = now;
}

extern int gameCombatCamera;
extern int gameReverseCameraYaw;
extern "C" float powf(float, float);
int netGetLocalPlayerNm(int);
int hudGetFadeIconPos(int, int);

// Exact with inline `min.s`: retail has the constant first (0x26e984, 0x26eb68), where C++ (?:, if, <?)
// puts it second. The helper of Camera::DisableZooming. See tools/fakematch_exceptions.txt.
// Turns the camera from the right stick, or eases it towards a goal yaw; f3C is the current turn speed.
void Camera::doUserYaw()
{
    int fade = 0;
    int clampIt = 1;
    int steady = 0;
    float amount = 0.0f;
    if (levelFlags & 0x2000000)
        return;
    if (f9C != 0.0f)
        return;
    int p = f40;
    int dir;
    amount = dabs(pad[p].rightX);
    if (f38) {
        fastestRotDirection(yaw, targetYaw, &dir);
        if (dir < 1000) {
            f3C = round(f3C * 0.85f);
            if (f3C < 50)
                f38 = 0;
        } else {
            f3C += f38 * 70;
        }
    } else if (f64) {
        clampIt = 0;
        fade = 1;
        short cur = yaw;
        int r = fastestRotDirection(cur, 0x3FFF - player[netGetLocalPlayerNm(0)].creature->heading, &dir);
        f3C = (short)(r * 70.0f * minF(1.0f, dir * 0.00025f));
    } else if (amount > 0.01f) {
        if (localNmPlayersAlive >= 3) {
            fade = 1;
        } else if (f160 && fD4 > 0.7f) {
            fade = 1;
            f3C = (short)(f3C * 0.95f);
        } else {
            float s = powf(__builtin_fabsf(pad[f40].rightX), 0.95f) * 70.0f * 8.0f;
            if (pad[f40].rightX < 0.0f)
                s = -s;
            if (gameReverseCameraYaw)
                s = -s;
            f3C = (short)(f3C + (s - f3C) * 0.125f);
        }
    } else if (!gameCombatCamera || f160 || zoomLevel || zoomMag != 1.0f || gameControlPaused) {
        steady = 1;
    } else if (localNmPlayersAlive > 0) {
        clampIt = 0;
        int r = fastestRotDirection(yaw, 0x3FFF - player[localPlayersAlive[0]].creature->heading, &dir);
        short v = (short)(r * 124.0f * powf(minF(1.0f, dir * (1.0f / 16000.0f)), 2.0f));
        float want = (short)(v * sqrtf(pad[f40].leftX * pad[f40].leftX + pad[f40].leftY * pad[f40].leftY));
        f3C = (short)(f3C + (want - f3C) * 0.1f);
    } else {
        steady = 1;
    }
    if (clampIt)
        f3C = clamp(f3C, -0x99, 0x99);
    if (steady && f3C) {
        f3C = f3C - (short)(f3C * 0.25f);
        if (f3C > -20 && f3C < 20)
            f3C = 0;
    }
    if (fade && amount > 0.5f) {
        fadeTimer[f40][0] = 0x78;
        fadeIconY[f40][0] = hudGetFadeIconPos(f40, 0);
    }
    int y = yaw;
    y += (short)(f3C * (60.0f * (1.0f / 60.0f)));
    yaw = y;
}
