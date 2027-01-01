// StaticFire::msg_draw (main/StaticFire), on its own.
#include "../ptrint.h"
#include "gameobject.h"
#include "creature.h"
#include "vec.h"

extern "C" char *strstr(const char *a, const char *b);
int gamePositionVisible(Point3 *at, float range);
extern char levelName[];        // (the short name of the level at 0x51)
extern _texture *haloTexture2, *haloTexture7, *haloTexture8;

// From `a` to `b`, as far as `t` says.
#define LERP(a, b, t) ((a) + ((b) - (a)) * (t))

// By the EE's own instructions, like minF in spellharmtouchrun.cpp: retail has the constant first.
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

// The glow of the fire, and its smoke: from its colour at the bottom to that of the fire's light, in the frost of Kelethin paler near the ground.
void StaticFire::msg_draw()
{
    int i = f7A;
    bool kelethin = strstr(levelName + 0x51, "kel") != 0;
    if (gamePositionVisible(&pos, 941.0f) && f6E && f7C && !f6D)
        P_FaceSprite(pos + Point3(0.0f, 0.0f, 12.0f), 26.0f, (f60 * 59.0f + 12000.0f) * f64, 185, 104, 81, 110, haloTexture2, 0, 6);
    while (i != f78) {
        Smokelet *s = &smokelets[i];
        Point3 at(pos.x + s->x * 0.0625f, pos.y + s->y * 0.0625f, pos.z + s->age * 0.0625f);
        if (gamePositionVisible(&at, 941.0f)) {
            float old = s->age * f5C;
            if (old > 1.0f)
                old = 1.0f;
            float fade = old;
            if (f6F) {
                old = fade + fade;
                if (old > 1.0f)
                    old = 1.0f;
            }
            float r, g, b;
            if (f7C && f6E) {
                float part = 1.0f - minF(1.0f, s->age * 0.0625f / (f60 * f64));
                r = LERP(LERP(56.0f, 10.0f, old), 188.0f, part);
                g = LERP(LERP(56.0f, 13.0f, old), 83.0f, part);
                b = LERP(LERP(56.0f, 14.0f, old), 69.0f, part);
            } else {
                r = LERP(56.0f, 10.0f, old) * 0.5f;
                g = LERP(56.0f, 13.0f, old) * 0.5f;
                b = LERP(56.0f, 14.0f, old) * 0.5f;
            }
            bool dim = false;
            if (kelethin) {
                float part = maxF(0.0f, minF(1.0f, (at.z - -480.0f) * 0.0020876825f));
                r = LERP(70.0f, r, part);
                g = LERP(102.0f, g, part);
                b = LERP(107.0f, b, part);
                if (part < 0.99698496f)
                    dim = true;
            }
            int turn = (ADDRESS_SEED(this) + frameNm) * 179 % 65536;
            if (i & 1)
                turn = -turn;
            P_FaceSprite(at, 5.0f, LERP(4800.0f, f68, old), (int)r, (int)g, (int)b, (int)LERP(171.0f, 0.0f, fade),
                         dim ? haloTexture8 : haloTexture7, turn, 1);
        }
        i++;
        if (i == f76)
            i = 0;
    }
}
