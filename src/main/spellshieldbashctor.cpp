// SpellShieldBash's constructor (unit main/SkillShieldBash), on its own for the same reasons as spellbashctor.cpp.
#include "player.h"
#include "list.h"
#include "vec.h"

void *lumpFindResource(char *lump, char *name);
extern unsigned int syncRandState;

void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);

void objectGetSortedCreatureList(Point3 at, short heading, float range, float cone, ListHead *out, Creature *except);

// Starts the bash animation and picks the first creature within reach that is not
// flagged 0x01000000 as the target.
SpellShieldBash::SpellShieldBash(int r, Creature *c, Skill *s) : Spell(r, c, s)
{
    ((Player *)c)->action = PLAYER_CASTING;
    AnimationHeader *h = (AnimationHeader *)lumpFindResource(c->resources->id, "bash.anm");
    animAddOneShot(&c->animation, h, 0.1f, 0.1f, 0x812);
    h->markers[1].time = 0.593998f;
    h->markers[1].bits = 2;
    struck = 0;
    hit = 0;
    f20 = 0;
    target = 0;
    ListHead found;
    objectGetSortedCreatureList(c->pos, c->heading, 100.0f, 90.0f, &found, 0);
    for (ListNode *n = found.first; n; n = n->next) {
        if (!(((Creature *)n->object)->flags & 0x01000000)) {
            target = (Creature *)found.first->object;
            break;
        }
    }
}
