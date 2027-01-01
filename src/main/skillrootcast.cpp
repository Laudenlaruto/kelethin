// SkillRoot::cast (unit main/SkillRoot).
#include "skill.h"
#include "spells.h"
#include "creature.h"
#include "list.h"
#include "vec.h"

struct AnimationHeader;
int soundPlaySequence(AnimationHeader *h, GameObject *at, float volume);
void *lumpFindResource(char *lump, char *name);
void objectGetSortedCreatureList(Point3 at, short heading, float range, float cone, ListHead *out, Creature *except);

// Roots the enemies in front of the caster.
Spell *SkillRoot::cast(int rank, Creature *c, Point3 at, short heading)
{
    int count = 0;
    int r = tweekRank(rank, 0x14);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_shock.anm"), c, 1.0f);
    int most = evaluateRampAtRank(0, r);
    ListHead unused;
    unused.first = 0;
    ListHead found;
    found.first = 0;
    objectGetSortedCreatureList(at, heading, 248.0f, 120.0f, &found, 0);
    for (ListNode *n = found.first; n && count < most; n = n->next) {
        Creature *o = (Creature *)n->object;
        if ((!c || c->isEnemy(o)) && !(o->flags & 0x01000000) && !isBoss(o) && o->stateTimer <= 0) {
            o->addSpell(new (blockAlloc(sizeof(SpellRoot))) SpellRoot(r, o, this));
            count++;
        }
    }
    return 0;
}

// The particles of the unit.
#include "particle.h"
ParticleDef roots(2, 85, 2, 114, 0, 80, 0, 99, 12.0f, 11.0f, -1.6f, 3, 2, 2, 0);
extern ParticleDef magic asm("magic_008D7630");
ParticleDef magic(42, 52, 217, 50, 255, 285, 0, 43, 28.0f, 0.0f, 24.0f, 1, 1, 8, 0);
extern ParticleDef miss asm("miss_008D7680");
ParticleDef miss(105, 100, 2, 139, 121, 23, 0, 0, 12.0f, 12.0f, -1.6f, 1, 2, 8, 0);
