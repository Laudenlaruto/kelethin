// SpellWizardBeam's constructor (unit main/SkillWizardBeam), on its own.
#include "player.h"
#include "list.h"
#include "vec.h"

extern unsigned int syncRandState;

short P_StartTrail(int f406, int width, float seconds, int flags, int r, int g, int b, int a);
unsigned int hsv(float h, float s, float v);
extern "C" float fmodf(float, float);
void *lumpFindResource(char *lump, char *name);
int soundPlaySequence(AnimationHeader *h, Point3 at, float volume);
void blockFree(void *p);

// A beam of three coloured trails plus a bolt per slot, the colours picked from a random hue (and the hue half a turn
// round); the skill's rank sets how many trail pairs follow.
SpellWizardBeam::SpellWizardBeam(int r, Creature *c, Skill *s) : Spell(r, c, s)
{
    float h = (float)(int)eRand() * 0.0000152587890625f;
    unsigned c1 = hsv(h, 0.8f, 1.0f);
    trailA = P_StartTrail(1, 200, 2.0f, 5, c1 & 0xFF, (c1 >> 8) & 0xFF, (c1 >> 16) & 0xFF, 128);
    h += 0.5f;
    unsigned c2 = hsv(fmodf(h, 1.0f), 0.9f, 1.0f);
    unsigned c3 = hsv(fmodf(h, 1.0f), 0.6f, 1.0f);
    trailB = P_StartTrail(1, 100, 2.0f, 5, c2 & 0xFF, (c2 >> 8) & 0xFF, (c2 >> 16) & 0xFF, 128);
    trailC = P_StartTrail(1, 100, 2.0f, 5, c3 & 0xFF, (c3 >> 8) & 0xFF, (c3 >> 16) & 0xFF, 128);
    started = 0;
    armsStarted = 0;
    for (int i = 0; i < 5; i++) {
        bolt[i].v = -100000;
        bolt[i].trail = P_StartTrail(6, 4000, 2.0f, 5, c1 & 0xFF, (c1 >> 8) & 0xFF, (c1 >> 16) & 0xFF, 32);
    }
    step = restStep = (float)(skill->evaluateRampAtRank(1, rank) * 2);
    armStep = (float)(skill->evaluateRampAtRank(3, rank) * 3);
    for (int i = 0; i < 6; i++)
        ramp[i] = armStep;
    color = c1;
    trailF = P_StartTrail(1, 300, 2.0f, 5, c1 & 0xFF, (c1 >> 8) & 0xFF, (c1 >> 16) & 0xFF, 128);
    nm = skill->evaluateRampAtRank(2, rank);
    if (nm >= 7)
        nm = 6;
    for (int i = 0; i < nm; i++) {
        trailD[i] = P_StartTrail(1, 100, 2.0f, 5, c1 & 0xFF, (c1 >> 8) & 0xFF, (c1 >> 16) & 0xFF, 128);
        trailE[i] = P_StartTrail(1, 100, 2.0f, 5, c2 & 0xFF, (c2 >> 8) & 0xFF, (c2 >> 16) & 0xFF, 128);
    }
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_wbeam.anm"), caster->pos, 1.0f);
}

// The particles of the unit.
#include "particle.h"
ParticleDef wizardbeamParticle1(295, 195, 111, 413, 226, 11, 14, -11, 4.0f, 6.0f, 0.0f, 2, 1, 0, 0);
ParticleDef wizardbeamParticle2(130, 116, 76, 87, 194, 120, 74, 0, 25.0f, 85.0f, 0.0f, 1, 1, 6, 0);
ParticleDef wizardbeamParticle3(0, 0, 0, 64, 34, 30, 21, 0, 0.0f, 80.0f, 0.0f, 2, 0, 6, 0);
