// SkillPoisonRain::cast (unit main/SkillPoisonRain), on its own.
#include "skillobjects.h"
#include "skill.h"
#include "new.h"
#include "vec.h"

struct _worldHeader;
extern _worldHeader *world;
float worldFindHeight(_worldHeader *w, Point3 at, float maxDelta);
void *blockAlloc(int size);
float icos(int a);
float isin(int a);

class GameObject;
struct AnimationHeader;


// *p += *q on the ground plane only.
inline void add2(Point3 *p, const Point3 *q) { p->x += q->x; p->y += q->y; }

// Drops a poison rain twelve steps ahead of the caster, on the ground there.
Spell *SkillPoisonRain::cast(int rank, Creature *c, Point3 at, short heading)
{
    int reach = evaluateRampAtRank(1, rank, (GameObject *)c);
    Point3 o;
    o.x = icos(heading) * reach * 12.0f;
    o.y = isin(heading) * reach * 12.0f;
    add2(&o, &at);
    o.z = 0.0f;
    o.z += worldFindHeight(world, o, reach) + 12.0f;
    new (blockAlloc(sizeof(PoisonRain))) PoisonRain(rank, (GameObject *)c, o, this, 0);
    return 0;
}
