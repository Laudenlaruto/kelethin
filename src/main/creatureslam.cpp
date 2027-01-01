// Creature::creatureSlamEffect (main/Creature), on its own.
#include "gameobject.h"
#include "creature.h"
#include "vec.h"

void *blockAlloc(int size);
extern ParticleDef creatureSlamParticle asm("slamParticle_004E20D0");    // static in the unit

inline void normalize(Point3 &v) { v *= 1.0f / sqrtf(dot(v, v)); }

// The way from `a` to `b`.
inline void between(Point3 *way, const Point3 &a, const Point3 &b)
{
    way->x = b.x - a.x;
    way->y = b.y - a.y;
    way->z = b.z - a.z;
}

// Sparks fly from the points of its weapon (resource `weapon`) to those of the one it hits, and it glows.
void Creature::creatureSlamEffect(Creature *other, int weapon)
{
    if (!other)
        return;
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
        P_AddParticle(&creatureSlamParticle, &to, &v, 0.0f);
    }
    glow.r = 0x8E;
    glow.g = glow.g2 = 0x3A;
    glow.b = glow.b2 = 0x52;
    glow.a = 0x40;
    new (blockAlloc(sizeof(LightEffect))) LightEffect(pos + Point3(0.0f, 0.0f, 44.0f), 255.0f, 103.0f, 115.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                                      120.0f, 60.0f, 0.5f, 1.2f);
}
