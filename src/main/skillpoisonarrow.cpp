// SkillPoisonArrow (main/SkillPoisonArrow).
#include "skillobjects.h"
#include "skill.h"
#include "vec.h"

void *blockAlloc(int size);

class GameObject;


// Looses an arrow from twelve units below the given point.
Spell *SkillPoisonArrow::cast(int rank, Creature *c, Point3 at, short heading)
{
    at.z -= 12.0f;
    void *mem = blockAlloc(sizeof(PoisonArrowProjectile));
    if (mem)
        new (mem) PoisonArrowProjectile(at, heading, (GameObject *)c, tweekRank(rank, 20), this);
    return 0;
}
