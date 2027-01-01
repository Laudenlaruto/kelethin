// SuperOrc::superorcSlamEffect (main/SuperOrc), on its own.
#include "gameobject.h"
#include "creature.h"
#include "vec.h"

void *blockAlloc(int size);
extern ParticleDef superorcSlamParticle asm("slamParticle_007D7AF0");    // static in the unit

inline void normalize(Point3 &v) { v *= 1.0f / sqrtf(dot(v, v)); }

// The way from `a` to `b`.
inline void between(Point3 *way, const Point3 &a, const Point3 &b)
{
    way->x = b.x - a.x;
    way->y = b.y - a.y;
    way->z = b.z - a.z;
}

// Sparks fly from the points of his weapon (resource `weapon`) to those of the one he hits, and he glows.
void SuperOrc::superorcSlamEffect(Creature *other, int weapon)
{
    int points = modelGetNmShadowPoints((_modelHeader *)resources[weapon].anim);
    int theirs = modelGetNmShadowPoints(other->getModel());
    for (int i = 0; i < 100; i++) {
        Point3 v, from, to;
        float size, size2;
        modelGetShadowPos((_modelHeader *)resources[weapon].anim, &animation, pos, heading, (int)eRand() % points, &from, &size, 0, 1.0f);
        modelGetShadowPos(other->getModel(), &other->animation, other->pos, other->heading, (int)eRand() % theirs, &to, &size2, 0, 1.0f);
        between(&v, from, to);
        normalize(v);
        v *= 30.0f;
        P_AddParticle(&superorcSlamParticle, &to, &v, 0.0f);
    }
    glow.r = glow.r2 = 110;
    glow.g = glow.g2 = 183;
    glow.b = glow.b2 = 255;
    glow.a = glow.pad = 100;
    new (blockAlloc(sizeof(LightEffect))) LightEffect(pos + Point3(0.0f, 0.0f, 44.0f), 110.0f, 183.0f, 255.0f, 100.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                                      120.0f, 60.0f, 0.5f, 1.2f);
}
