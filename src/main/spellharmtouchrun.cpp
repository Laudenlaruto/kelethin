// SpellHarmTouch::run (main/SpellHarmTouch).
#include "spells.h"
#include "creature.h"
#include "vec.h"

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

void SpellHarmTouch::run(Point3 p, short heading)
{
    left -= 0.016666666f;
    if (left < 0.0f) {
        delete this;
    } else {
        float t = minF(1.0f, left);
        ((Creature *)caster)->glow.a = 0x71;
        int v = (int)(t * 128.0f);
        ((Creature *)caster)->glow.g2 = v;
        ((Creature *)caster)->glow.g = v;
    }
}
