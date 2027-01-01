// SkillFireStorm (main/SkillFireStorm).
#include "player.h"
#include "skillobjects.h"
#include "skill.h"
#include "vec.h"

struct _worldHeader;
extern _worldHeader *world;
float worldFindHeight(_worldHeader *w, Point3 at, float maxDelta);
int playerGetSkillRank(int p, int skill);
void *blockAlloc(int size);
float icos(int a);
float isin(int a);

// A player can cast it only where the ground twelve steps ahead is within 0x48 of their own height.
int SkillFireStorm::canCast(Creature *c)
{
    Player *p = (Player *)c;
    if (p->flags & 0x40) {
        float reach = evaluateRampAtRank(1, playerGetSkillRank(p->slot, 7));
        Point3 at;
        at.x = icos(p->heading) * reach * 12.0f;
        at.y = isin(p->heading) * reach * 12.0f;
        at.z = 0.0f;
        Point3 *q = &p->pos;
        at.x += q->x;
        at.y += q->y;
        int d = (int)(worldFindHeight(world, at, reach) - p->pos.z);
        d = __builtin_abs(d);
        if (d >= 0x49)
            return 0;
    }
    return 1;
}

class GameObject;


// Drops a firestorm twelve steps ahead of the caster, on the ground there.
Spell *SkillFireStorm::cast(int rank, Creature *c, Point3 at, short heading)
{
    float reach = evaluateRampAtRank(1, rank);
    Point3 o;
    o.x = icos(heading) * reach * 12.0f;
    float y = isin(heading) * reach * 12.0f;
    Point3 *op = &o;
    op->y = y;
    op->x += at.x;
    op->z = 0.0f;
    op->y += at.y;
    op->z += worldFindHeight(world, o, reach);
    op->z += 6.0f;
    new (blockAlloc(sizeof(FireStorm))) FireStorm(rank, (GameObject *)c, o, this);
    return 0;
}
