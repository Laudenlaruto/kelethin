// SkillSummonSkeleton::canCast (unit main/SkillSummonSkeleton), on its own.
#include "player.h"
#include "skill.h"

void *objectFindObject(char *name);
extern char *skelightName[4];   // the name of the light each player's skeleton spell leaves in the world

// Only a player can summon, and only while their skeleton's light is not in the world yet.
int SkillSummonSkeleton::canCast(Creature *c)
{
    if ((c->flags & 0x40) && (unsigned)((Player *)c)->slot < 4) {
        if (!objectFindObject(skelightName[((Player *)c)->slot]))
            return 1;
    }
    return 0;
}
