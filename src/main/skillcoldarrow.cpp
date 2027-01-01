// SkillColdArrow::cast (unit main/ColdArrowProjectile).
#include "skillobjects.h"
#include "skill.h"
#include "vec.h"

void *blockAlloc(int size);

class GameObject;


// Looses an arrow from twelve units below the given point.
Spell *SkillColdArrow::cast(int rank, Creature *c, Point3 at, short heading)
{
    at.z -= 12.0f;
    void *mem = blockAlloc(sizeof(ColdArrowProjectile));
    if (mem)
        new (mem) ColdArrowProjectile(at, heading, (GameObject *)c, tweekRank(rank, 20), this);
    return 0;
}
