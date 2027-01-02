// SkillFrostStorm (main/SkillFrostStorm).
#include "gameobject.h"
#include "skill.h"
#include "balance.h"

// Sets the per-rank ramps: the first set ramp by ramp, then the second.
void SkillFrostStorm::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 20;
    rampRate[0] = 3.999983f;
    rampLevel[1] = 1;
    rampBase[1] = 2;
    rampRate[1] = 0.336983f;
    rampLevel[2] = 1;
    rampBase[2] = 2;
    rampRate[2] = 0.333001f;
    rampLevel[3] = 1;
    rampBase[3] = 31;
    rampRate[3] = 2.046986f;
    rampLevel[4] = 1;
    rampBase[4] = 40;
    rampRate[4] = 4.999758f;
    rampLevel2[0] = 1;
    rampBase2[0] = 2;
    rampRate2[0] = 2.0f;
    rampLevel2[1] = 1;
    rampBase2[1] = 2;
    rampRate2[1] = 0.1f;
    rampLevel2[2] = 1;
    rampBase2[2] = 3;
    rampRate2[2] = 0.05f;
    rampLevel2[3] = 1;
    rampBase2[3] = 31;
    rampRate2[3] = 1.0f;
}

#include "vec.h"

float icos(int a);
float isin(int a);

// Calls down a frost storm a few strides ahead of the caster, drifting in the direction it faces.
Spell *SkillFrostStorm::cast(int rank, Creature *c, Point3 at, short heading)
{
    rank = tweekRank(rank, 20);
    Point3 dir;
    Point3 pos = at + Point3(icos(heading) * 3.0f * 12.0f, isin(heading) * 3.0f * 12.0f, 0.0f);
    int count = spellDamage(evaluateRampAtRank(0, rank), c);
    int scale = evaluateRampAtRank(1, rank) * 12;
    int delay = evaluateRampAtRank(2, rank) * 60;
    int speed = evaluateRampAtRank(3, rank);
    dir.x = icos(heading) * speed;
    dir.y = isin(heading) * speed;
    dir.z = 0.0f;
    new (blockAlloc(sizeof(FrostStormSpell))) FrostStormSpell(pos, delay, (float)scale, count, (GameObject *)c, dir);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_froststorm.anm"), (GameObject *)c, 1.0f);
    return 0;
}
