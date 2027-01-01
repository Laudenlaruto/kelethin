// lightCharacterShadow (main/Light), on its own.
#include "light.h"
#include "vec.h"

// The larger and the smaller of two, by the EE's own instructions, as in lightFloorSprite of the same unit (0x0013D64C max.s f0,f0,f3; 0x0013D650 min.s f0,f0,f2).
static inline float maxF(float a, float b)
{
#ifdef FAYDARK_PC
    return a > b ? a : b;
#else
    float r;
    asm("max.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
    return r;
#endif
}

static inline float minF(float a, float b)
{
#ifdef FAYDARK_PC
    return a < b ? a : b;
#else
    float r;
    asm("min.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
    return r;
#endif
}

inline float distanceSq(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

// The way from `b` to `a`.
inline void between(Point3 *way, const Point3 &a, const Point3 &b)
{
    way->x = a.x - b.x;
    way->y = a.y - b.y;
    way->z = a.z - b.z;
}

extern "C" int sprintf(char *, const char *, ...);
void fontPrintf(int x, int y, char *fmt, ...);
// Retail has an object of 16 bytes below found[] and nothing uses it, as in runObjectsTask: a block that never runs, with a text of that size.
static const int debugShadows = 0;

// Finds the three lights that matter most at `pos` (the nearest, less their reach) and puts down for each where it comes from and how strong it is, for
// the shadows of a character. The same three light the character itself (lightSetupForCharacter).
void lightCharacterShadow(Point3 pos, LightResult *out)
{
    if (debugShadows) {
        char text[16];
        sprintf(text, "%f %f", pos.x, pos.y);
        fontPrintf(20, 20, text);
    }
    Light *found[32];
    findLightsAtPoint(pos, found, 32);
    int first = 0x1000001F;
    int second = 0x1000001F;
    int third = 0x1000001F;
    int i;
    for (i = 0; found[i]; i++) {
        Light *l = found[i];
        int rank = (int)(distanceSq(pos, *(Point3 *)&l->x) - l->radius * l->radius) << 7 | i;
        int more = first < rank ? rank : first;
        first = first < rank ? first : rank;
        int last = second < more ? more : second;
        second = second < more ? second : more;
        third = third < last ? third : last;
    }
    found[31] = 0;
    Light *best[3];
    best[0] = found[first & 0x1F];
    saveBestList[0] = best[0];
    best[1] = found[second & 0x1F];
    saveBestList[1] = best[1];
    best[2] = found[third & 0x1F];
    saveBestList[2] = best[2];
    saveValid = 1;
    for (i = 0; i < 3; i++) {
        Light *l = best[i];
        if (!l)
            break;
        Point3 way;
        between(&way, *(Point3 *)&l->x, pos);
        float flat = sqrtf(way.x * way.x + way.y * way.y);
        float far = sqrtf(way.x * way.x + way.y * way.y + way.z * way.z);
        if (flat > 63.5f) {
            float part = 127.0f / flat;
            way.x *= part;
            way.y *= part;
        } else {
            way.x *= 2.0f;
            way.y *= 2.0f;
        }
        signed char *to = (signed char *)out;
        to[i * 3] = (int)way.x;
        to[i * 3 + 1] = (int)way.y;
        float near = minF(maxF((l->radius - far) / l->radius, 0.0f), 1.0f) * 126.0f;
        to[i * 3 + 2] = (int)near;
    }
    for (; i < 3; i++)
        out->light[i][2] = 0;
    out->dirX = (int)(scene.dir0.x * 127.0f);
    out->dirY = (int)(scene.dir0.y * 127.0f);
    out->flags = 24;
}
