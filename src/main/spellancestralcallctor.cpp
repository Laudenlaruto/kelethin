// SpellAncestralCall::SpellAncestralCall (unit main/SkillAncestralCall), on its own: the skill virtuals and the spell's
// layout are declared by what is used (same arrangement as spellfireflares.cpp).
#include "gameobject.h"
#include "net.h"
#include "player.h"
#include "list.h"
#include "item.h"
#include "vec.h"

void *blockAlloc(int size);
void *lumpFindResource(char *lump, char *name);
int soundPlaySequence(AnimationHeader *h, GameObject *at, float volume);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
int P_CreateParticleSystem();
int sprintf(char *buf, const char *fmt, ...);
extern int frameNm;

// Plays the call's sound and animation on the caster, lights the caster and starts the aura's particles.
SpellAncestralCall::SpellAncestralCall(int r, Creature *c, Skill *s) : Spell(r, c, s)
{
    char name[0x40];
    target = (Player *)c;
    time = 0.0f;
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_bw_ancestral.anm"), (GameObject *)c, 1.0f);
    if (player[target->slot].animSet == 0)
        sprintf(name, "ohw_warcry.anm");
    else if (player[target->slot].animSet == 5)
        sprintf(name, "nw_warcry.anm");
    else if (player[target->slot].animSet == 2)
        sprintf(name, "dha_warcry.anm");
    else if (player[target->slot].animSet == 1)
        sprintf(name, "dhs_warcry.anm");
    else if (player[target->slot].animSet == 3)
        sprintf(name, "l_warcry.anm");
    else if (player[target->slot].animSet == 7)
        sprintf(name, "dw_warcry.anm");
    else
        sprintf(name, "nw_warcry.anm");
    animAddOneShot(&target->animation, (AnimationHeader *)lumpFindResource(*(char **)target->resources, name), 0.1f, 0.1f, 0x22);
    if (!(caster->flags & 0x20000)) {
        new (blockAlloc(sizeof(LightEffect))) LightEffect(target->pos + Point3(0.0f, 0.0f, 36.0f), 0.0f, 155.0f, 255.0f, -96.0f, 0.0f, 0.0f, 0.0f, 0.0f, 180.0f, 144.0f, 0.0f, 5.0f,
                        target, 0);
        target->action = PLAYER_CASTING;
        startFrame = frameNm;
        called = 0;
        for (int i = 0; i < 3; i++)
            lightning[i] = 0;
        duration = skill->evaluateRampAtRank(2, rank);
        radiusSq = skill->evaluateRampAtRank(3, rank) * 12;
        particles = P_CreateParticleSystem();
    }
}
