// SkillSummonSkeleton::cast (unit main/SkillSummonSkeleton), on its own.
#include "skill.h"
#include "creature.h"
#include "monsters.h"
#include "player.h"
#include "vec.h"
#include "balance.h"

extern ParticleDef summonskeletonParticle1;
extern ParticleDef summonskeletonParticle2;
extern char *skelightParams[][2];   // per player: the parameters of the skelight that player summons
extern unsigned int eRandState;
int soundPlaySequence(AnimationHeader *h, Point3 at, float volume);
void *blockAlloc(int size);

// Inlined here; its out-of-line copy is in spellsummonskeletonctor.cpp.
inline SpellSummonSkeleton::SpellSummonSkeleton(int rank, Creature *c, Skill *skill, Creature *minion) : Spell(rank, c, skill)
{
    if (minion)
        listOnewayLink(&skeleton, LINKS(minion), minion);
}

inline int randomNumber()
{
    eRandState = eRandState * 0x19660D + 0x3C6EF35F;
    return eRandState >> 16;
}

inline Point3 randomPoint()
{
    Point3 p;
    do {
        p.x = randomNumber() * 0.0000152587890625f * 2.0f - 1.0f;
        p.y = randomNumber() * 0.0000152587890625f * 2.0f - 1.0f;
        p.z = randomNumber() * 0.0000152587890625f * 2.0f - 1.0f;
    } while (p.x * p.x + p.y * p.y + p.z * p.z > 1.0f);
    return p;
}

// Particles rise from the points of the caster's model and stream from them to `at`, then a skelight appears in front of `at`, sometimes
// one of the better kind (1). A spell keeps hold of it.
Spell *SkillSummonSkeleton::cast(int rank, Creature *c, Point3 at, short heading)
{
    c->glow.r2 = -0x80;
    c->glow.g2 = -0x6E;
    c->glow.b2 = -0x80;
    c->glow.pad = 0x1E;
    Point3 where, start, vel;
    int points = modelGetNmShadowPoints(c->getModel());
    if (points) {
        for (int i = 0; i < 32; i++) {
            modelGetShadowPos(c->getModel(), &c->animation, c->pos, c->heading, randomNumber() % points, &start, 0, 0, 1.0f);
            start += randomPoint() * 0.236998f;
            vel = randomPoint() * 0.068005f;
            P_AddParticle(&summonskeletonParticle1, &start, &vel, 0.0f);
        }
        for (int i = 0; i < 200; i++) {
            modelGetShadowPos(c->getModel(), &c->animation, c->pos, c->heading, randomNumber() % points, &start, 0, 0, 1.0f);
            vel = at - start;
            vel *= -2.000438f;
            P_AddParticle(&summonskeletonParticle2, &start, &vel, 0.0f);
        }
    }
    where = at;
    where.x += icos(heading) * 36.0f;
    where.y += isin(heading) * 36.0f;
    where.z = worldFindHeight(world, where, 12.0f);
    float roll = syncRand() * 0.0000152587890625f;
    int power = evaluateRampAtRank(0, rank);
#ifdef FAYDARK_PC
    power = skeletonPower(c, power, rank);
#endif
    char **params = 0;
    if ((c->flags & 0x40) && (unsigned)((Player *)c)->slot < 4)
        params = skelightParams[((Player *)c)->slot];
    Skelight *minion;
    if (roll < evaluateRampAtRank(1, rank) * 0.01f)
        minion = new (blockAlloc(sizeof(Skelight))) Skelight(where, heading, params, 1, power);
    else
        minion = new (blockAlloc(sizeof(Skelight))) Skelight(where, heading, params, 0, power);
    if (minion && rank > 0) {
        minion->flags64 |= 0x400000;
        minion->charmTimer = -1;
        if (c->flags & 0x40)
            minion->f55 = ((Player *)c)->slot;
    }
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_de_sumskel.anm"), at, 1.0f);
    if (!minion)
        return 0;
    return new (blockAlloc(sizeof(SpellSummonSkeleton))) SpellSummonSkeleton(rank, c, this, minion);
}

// The particles of the unit.
#include "particle.h"
ParticleDef summonskeletonParticle1(22, 21, 6, 200, 20, 19, 6, 0, 100.0f, -3.0f, 0.0f, 1, 0, 4, 0);
ParticleDef summonskeletonParticle2(50, 50, 60, 255, 0, 0, 0, 255, 50.0f, 50.0f, 0.0f, 1, 2, 6, 0);
