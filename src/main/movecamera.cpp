// moveCamera (unit main/playerSelectionStart): one frame of the camera move between two selection positions: the hermite blend of the
// camera position, the interpolated scene light and the yaw and pitch of the game camera.
#include "net.h"
#include "math3d.h"
#include "vec.h"

struct LightInfo {
    float f[8];
};

extern Point3 p1, p2, v1, v2;
extern int src, dst;
extern float delta;
extern float hermiteTime;
extern float hermDeltaScale;
extern unsigned short pitch1, pitch2;
extern unsigned short yaws[];
extern LightInfo lightInfo[];
extern Matrix33 lightMats[];
extern Camera *gameCam;

void evalHermite3D(float t, Point3 *p0, Point3 *p1, Point3 *m0, Point3 *m1, Point3 *out);
void getTweeks(int i, short *a, short *b, Point3 *out);
void initPosition(int a, int b);
void matRot(Matrix33 *m, int axis, short ang);
short lerpShortRot(short a, short b, float t, float c, float d);
void lightSetSceneLights(Point3 dir, int r, int g, int b, int a, int ar, int ag, int ab, int aa, int level);

static inline float lerp(float a, float b, float t)
{
    return a + (b - a) * t;
}

static inline int roundF(float f)
{
    return (int)(f >= 0.0f ? f + 0.5f : f - 0.5f);
}

int moveCamera(void)
{
    Point3 pos;
    Point3 t1;
    Point3 t2;
    Point3 a;
    Point3 b;
    Point3 l1;
    Point3 l2;
    Point3 up(0.0f, -1.0f, 0.0f);
    short yaw1, yaw2, tilt1, tilt2;
    Matrix33 m;
    int moving = 1;
    if (delta == 0.0f)
        moving = 0;
    if (delta > 0.0f && dst == src)
        hermiteTime = 1.0f;
    if (delta < 0.0f && dst == src)
        hermiteTime = 0.0f;
    getTweeks(src, &yaw1, &tilt1, &t1);
    getTweeks(dst, &yaw2, &tilt2, &t2);
    a = p1 + t1;
    b = p2 + t2;
    evalHermite3D(hermiteTime, &a, &b, &v1, &v2, &pos);
    float t = evalHermite(hermiteTime, 0.0f, 1.0f, 0.5f, 0.5f);
    m = lightMats[src];
    matRot(&m, 2, (short)(lightInfo[src].f[1] * (1.0f / 360.0f) * 65536.0f));
    matRot(&m, 0, (short)(lightInfo[src].f[0] * (1.0f / 360.0f) * 65536.0f));
    matTransform(&l1, &m, &up);
    m = lightMats[dst];
    matRot(&m, 2, (short)(lightInfo[dst].f[1] * (1.0f / 360.0f) * 65536.0f));
    matRot(&m, 0, (short)(lightInfo[dst].f[0] * (1.0f / 360.0f) * 65536.0f));
    matTransform(&l2, &m, &up);
    lightSetSceneLights(Point3(lerp(l1.x, l2.x, t), lerp(l1.y, l2.y, t), lerp(l1.z, l2.z, t)),
                        roundF(lerp(lightInfo[src].f[2], lightInfo[dst].f[2], t)), roundF(lerp(lightInfo[src].f[3], lightInfo[dst].f[3], t)),
                        roundF(lerp(lightInfo[src].f[4], lightInfo[dst].f[4], t)), 0,
                        roundF(lerp(lightInfo[src].f[5], lightInfo[dst].f[5], t)), roundF(lerp(lightInfo[src].f[6], lightInfo[dst].f[6], t)),
                        roundF(lerp(lightInfo[src].f[7], lightInfo[dst].f[7], t)), 0, 0x80);
    gameCam->SetYaw(lerpShortRot(yaws[src] + yaw1, yaws[dst] + yaw2, t, -1.0f, -1.0f));
    gameCam->SetPitch(lerpShortRot(pitch1 + tilt1, pitch2 + tilt2, t, -1.0f, -1.0f));
    gameCam->BuildMatrix(pos.x, pos.y, pos.z, 0);
    hermiteTime += delta * hermDeltaScale * (60.0f * (1.0f / 60.0f));
    if (hermiteTime > 1.0f) {
        hermiteTime = delta = 0.0f;
        initPosition(dst, src);
    }
    if (hermiteTime < 0.0f)
        hermiteTime = delta = 0.0f;
    return moving;
}
