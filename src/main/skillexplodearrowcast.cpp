// SkillExplodeArrow::cast (unit main/ExplodeArrowProjectile), on its own.
#include "skillobjects.h"
#include "skill.h"
#include "vec.h"

void *blockAlloc(int size);

class GameObject;

// Launches the arrow 12 units below the given point; the caller gets no handle back.
Spell *SkillExplodeArrow::cast(int rank, Creature *c, Point3 at, short heading)
{
    int level = tweekRank(rank, 9);
    at.z -= 12.0f;
    ExplodeArrowProjectile *s = (ExplodeArrowProjectile *)blockAlloc(sizeof(ExplodeArrowProjectile));
    if (s != 0)
        new (s) ExplodeArrowProjectile(at, heading, (GameObject *)c, level, this);
    return 0;
}
