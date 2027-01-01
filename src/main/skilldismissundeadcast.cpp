// SkillDismissUndead::cast (unit main/SkillDismissUndead), on its own.
#include "gameobject.h"
#include "skill.h"
#include "vec.h"

void *blockAlloc(int size);

// Starts the holy bolt; the caller gets no handle back.
Spell *SkillDismissUndead::cast(int rank, Creature *c, Point3 at, short heading)
{
    HolyBolt *s = (HolyBolt *)blockAlloc(sizeof(HolyBolt));
    if (s != 0)
        new (s) HolyBolt(at, heading, rank, c, this);
    return 0;
}
