// SpellCyclone's constructor (unit main/SkillCyclone), on its own for the same reasons as spellconvertenemyctor.cpp.
#include "lightstruct.h"
#include "player.h"
#include "list.h"
#include "vec.h"

void *lumpFindResource(char *lump, char *name);
int soundPlaySequence(AnimationHeader *h, GameObject *at, float volume);
void animAdd(AnimationState *a, AnimationHeader *h, int mode);
void playerPlaySound(int player, int sound);
void objectGetListInRadius(Point3 at, short r, float range, ListHead *out);
extern int frameNm;
extern unsigned int syncRandState;

void lightAdd(Light *l);

#include "lightset.h"

// The constructor: a brown light on the caster, the cyclone
// animation played on it for evaluateRampAtRank(1) seconds, and (unless the caster is flagged 0x20000) every creature in a
// 480-unit radius is linked as a victim.
SpellCyclone::SpellCyclone(int r, Creature *c, Skill *s) : Spell(r, c, s),
      light(c->pos, 158, 111, 67, 0, 36.0f, 0.0f)
{
    lightFrame = frameNm;
    ((Player *)c)->action = PLAYER_CASTING;
    anim = (AnimationHeader *)lumpFindResource(*(char **)c->resources, "cyclone1.anm");
    left = anim->length * 0.016666666f * skill->evaluateRampAtRank(1, rank);
    anim->markers[0].time = 0.05f;
    anim->markers[0].bits = 1;
    animAdd(&c->animation, anim, 0x23);
    ending = 0;
    over = 0;
    angle = eRand();
    topAngle = eRand();
    base = c->pos;
    if (!(caster->flags & 0x20000)) {
        playerPlaySound(((Player *)c)->slot, 10);
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_bw_cyclone.anm"), (GameObject *)c, 1.0f);
        ListHead found;
        objectGetListInRadius(c->pos, c->heading, 480.0f, &found);
        for (ListNode *n = found.first; n; n = n->next)
            listOnewayLink(&victims, LINKS((GameObject *)n->object), n->object);
    }
}

// The particles of the unit.
#include "particle.h"
ParticleDef swirlParticle(35, 37, 20, 52, 129, 83, 55, 9, 47.0f, 30.0f, -3.4f, 0, 1, 6, 0);
ParticleDef spark(306, 317, 75, 111, 99, 168, 82, 91, 62.0f, 1.0f, -6.6f, 2, 1, 8, 0);
