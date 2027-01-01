// WaveMaker's constructor for levels (main/Prop), on its own.
#include "gameobject.h"
#include "line.h"
#include "objectlists.h"
#include "math3d.h"
#include "vec.h"

void objectAddToRunList(GameObject *o);
float worldFindHeight(_worldHeader *w, Point3 at, float radius);
int worldCheckForWater(_worldHeader *w, Point3 at, float radius, float *height);
int gameLineGet(char *name);
Line *gameLineGetPtr(int line);
extern "C" void *memset(void *, int, __SIZE_TYPE__);
extern int splashInfoBits[];            // one bit for each wavelet: it hits a wall
extern unsigned char range[];           // how many steps of 24 each wavelet runs before it meets the land, 0 when it never does

inline int nearestInt(float v)
{
    if (v >= 0.0f)
        return (int)(v + 0.5f);
    return (int)(v - 0.5f);
}

inline void cross(Point3 *out, const Point3 &a, const Point3 &b)
{
    Point3 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    *out = r;
}

// The waves along the line "wave" of the level: for each piece of the line how they are turned, and for a wavelet every 17 units how far it runs until the
// land rises to four under the water, and whether a wall stands there.
WaveMaker::WaveMaker(Point3 at, short h, char **tags) : GameObject(at, 0, tags)
{
    Point3 start, from, step, side;
    Point3 up(0.0f, 0.0f, 1.0f);
    int n = 0;
    Point3 front(0.0f, -1.0f, 0.0f);
    Point3 q, way;
    Matrix33 m;
    objectAddToRunList(this);
    flags |= 1;
    line = gameLineGetPtr(gameLineGet("wave"));
    start = line->points[0].pos;
    start.z = worldFindHeight(world, start, 32.0f);
    worldCheckForWater(world, start, 32.0f, &waterHeight);
    int i;
    for (i = 0; i < line->count; i++) {
        cross(&side, line->points[i].bisect, up);
        side *= 1.0f / sqrtf(dot(side, side));
        waves[i].f00[0] = side.x;
        waves[i].f00[1] = side.y;
        waves[i].f00[2] = side.z;
        waves[i].f00[3] = -line->points[i].bisect.x;
        waves[i].f00[4] = -line->points[i].bisect.y;
        waves[i].f00[5] = -line->points[i].bisect.z;
        waves[i].f00[6] = up.x;
        waves[i].f00[7] = up.y;
        waves[i].f00[8] = up.z;
    }
    int pieces = line->count - (line->closed == 0);
    memset(splashInfoBits, 0, 504);
    for (i = 0; i < pieces; i++) {
        LinePoint *p = &line->points[i];
        from = p->pos;
        step = p->dir * 17.0f;
        for (float t = 0.0f; t <= p->seg; t += 17.0f) {
            getWaveletMat(i, t / p->seg, &m);
            matTransform(&way, &m, &front);
            way *= 24.0f;
            range[n] = 0;
            q = from;
            do {
                float floor = worldFindHeight(world, q, 8.0f);
                if (waterHeight - floor < 4.0f) {
                    if (floor - waterHeight > 12.0f)
                        splashInfoBits[n >> 5] |= 1 << (n & 31);
                    break;
                }
                q += way;
                range[n]++;
            } while (range[n] < 255);
            if (range[n] == 255)
                range[n] = 0;
            n++;
            from += step;
        }
    }
    f75C = nearestInt(n * 0.1f);
    f756 = 0x4A8;
    age = 0;
}
