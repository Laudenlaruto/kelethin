// lightFloorSprite (main/Light), on its own.
#include "light.h"
#include "vec.h"

// Exact (154 of 154) with the helpers for max.s and min.s, which each function needs a yes for. In retail: the value first and the constant second, with a
// register of their own for the result (0x0013D90C max.s f0,f21,f1; 0x0013D910 min.s f21,f0,f2; the same for the two others); ?: and inline functions give
// 143 of 154.
// The larger and the smaller of two, by the EE's own instructions (as in explodearrowcollision.cpp).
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

// The colour of what lies on the floor at `pos`: the lights that reach the floor, the scene's light where the map lets it through, and the ambient light.
unsigned lightFloorSprite(Point3 pos)
{
    Light *found[32];
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    findLightsAtPoint(pos, found, 32);
    for (int i = 0; found[i]; i++) {
        Light *l = found[i];
        if (!l->castsFloorLight)
            continue;
        Point3 way = *(Point3 *)&l->x - pos;
        float far2 = way.x * way.x + way.y * way.y + way.z * way.z;
        float part = 1.0f / sqrtf(far2);
        float bright = (l->radius * l->radius - far2) * l->intensity;
        if (!l->castsFloorLight)
            bright *= 0.25f;
        bright *= way.z * part;
        bright = maxF(bright, 0.0f);
        bright = minF(bright, 1.0f);
        r += l->colR * bright;
        g += l->colG * bright;
        b += l->colB * bright;
    }
    float bright = scene.dir0.z;
    if (world)
        bright *= worldQueryLightMap(world, pos);
    bright = maxF(bright, 0.0f);
    r += scene.colC[0] * bright;
    g += scene.colC[1] * bright;
    b += scene.colC[2] * bright;
    r += scene.ambient[0];
    g += scene.ambient[1];
    b += scene.ambient[2];
    r = minF(maxF(r, 0.0f), 255.0f);
    g = minF(maxF(g, 0.0f), 255.0f);
    b = minF(maxF(b, 0.0f), 255.0f);
    return (int)r | (int)g << 8 | (int)b << 16;
}
