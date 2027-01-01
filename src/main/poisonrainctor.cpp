// PoisonRain::PoisonRain (unit main/SkillPoisonRain), on its own.
#include "skillobjects.h"

void objectAddToRunList(GameObject *o);
#include "vec.h"

void *blockAlloc(int size);
int soundPlaySequence(AnimationHeader *h, GameObject *at, float volume);

// A poison cloud that spreads over a radius for a while, with a green light and an optional sound. A caster that is no player gets it 40
// frames later.
PoisonRain::PoisonRain(int r, GameObject *owner, Point3 at, Skill *sk, AnimationHeader *anim) : GameObject(at, 0, 0)
{
    flags |= 0x421B;
    rank = r;
    skill = sk;
    listOnewayLink(&source, LINKS(owner), owner);
    reach = skill->evaluateRampAtRank(1, rank, &source) * 12;
    if ((owner->flags & 0x20) && !(owner->flags & 0x40))
        start = (int)(frameNm + 40.499997f);
    else
        start = 0;
    stop = start + skill->evaluateRampAtRank(2, rank, &source) * 60;
    new (blockAlloc(sizeof(LightEffect))) LightEffect(at + Point3(0.0f, 0.0f, 12.0f), 0.0f, 255.0f, 0.0f, 100.0f, 0.0f, 255.0f, 0.0f, 100.0f, reach, reach * 2.0f,
                                       0.65f, skill->evaluateRampAtRank(2, rank, &source) + 0.675f, 0, 1);
    damage = skill->evaluateRampAtRank(0, rank, &source);
    sound = -1;
    if (anim)
        sound = soundPlaySequence(anim, this, 1.0f);
    objectAddToRunList(this);
}

// The particles of the unit.
#include "particle.h"
ParticleDef poisonrainParticle1(20, 80, 20, 0, 20, 80, 20, 175, 4.838f, 0.0f, 0.0f, 1, 2, 4, 0);
ParticleDef poisonrainParticle2(50, 200, 50, 100, 100, 250, 100, 0, 1.0f, 10.0f, 0.0f, 1, 1, 7, 0);
