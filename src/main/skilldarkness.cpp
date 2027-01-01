// Unit main/SkillDarkness.
#include "creature.h"
#include "skillobjects.h"
#include "skill.h"

#include "vec.h"

void *blockAlloc(int size);
float icos(int a);
float isin(int a);

class GameObject;

inline void scale(Point3 &a, float s)
{
    a.x *= s;
    a.y *= s;
    a.z *= s;
}

inline Point3 raised(const Point3 &a, const Point3 &o) { return Point3(a.x + o.x, a.y, a.z + o.z); }

// Throws a darkness bolt along the heading from 36 units above the caster.
Spell *SkillDarkness::cast(int rank, Creature *c, Point3 at, short heading)
{
    Point3 dir(icos(heading), isin(heading), 0.0f);
    scale(dir, 373.0f);
    void *mem = blockAlloc(sizeof(DarknessProjectile));
    if (mem)
        new (mem) DarknessProjectile(raised(c->pos, Point3(0.0f, 0.0f, 36.0f)), dir, this, rank,
                                     (GameObject *)c);
    return 0;
}

// Sets the per-rank ramps: base values and the rate each rank adds.
void SkillDarkness::initRamps()
{
    rampBase[0] = 0x32;
    rampRate[0] = 1.9999799729f;
    rampBase[1] = 0x14;
    rampRate[1] = 3.0000019074f;
    rampRate[2] = 0.3330029846f;
    rampRate[3] = 0.5000009537f;
    rampLevel[0] = 1;
    rampLevel[1] = 1;
    rampLevel[2] = 1;
    rampBase[2] = 1;
    rampLevel[3] = 1;
    rampBase[3] = 1;
    rampLevel[4] = 1;
    rampBase[4] = 0x21;
    rampRate[4] = 3.9998338226f;
}

// The particles of the unit.
#include "particle.h"
ParticleDef darkParticle(33, 33, 33, 63, 7, 6, 7, 63, 93.0f, 0.9f, 0.9f, 1, 0, 6, 0);
