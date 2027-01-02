// Constant level requirements and energy costs of the player skills; moves into the per-skill units
// (main/SkillBlessed, main/SkillFireStorm, ...) as they are decompiled.
#include "../ptrint.h"
#include "skill.h"
#include "balance.h"


// getEnergyCost is either a base value looked up through the vtable, or a linear ramp (level - 1) * a + b.
float SkillShockOfFire::getEnergyCost(int level) { return energyCostRamp4(level, 20); }
float SkillFrostStorm::getEnergyCost(int level) { return energyCostRamp4(level, 20); }
float SkillBlessed::getEnergyCost(int level) { return energyCostRamp4(level, 1); }
float SkillRoot::getEnergyCost(int level) { return energyCostRamp4(level, 20); }
float SkillCriticalHit::getEnergyCost(int level) { return energyCostRamp4(level, 20); }
float SkillRangerCriticalHit::getEnergyCost(int level) { return energyCostRamp4(level, 20); }
float SkillHealing::getEnergyCost(int level) { return energyCostRamp4(level, 14); }
float SkillBash::getEnergyCost(int level) { return energyCostRamp4(level, 19); }
float SkillClericRoot::getEnergyCost(int level) { return energyCostRamp4(level, 20); }
float SkillCyclone::getEnergyCost(int level) { return energyCostRamp4(level, 20); }
float SkillConvertEnemy::getEnergyCost(int level) { return energyCostRamp4(level, 4); }
float SkillConvertUndead::getEnergyCost(int level) { return energyCostRamp4(level, 10); }
float SkillPoisonArrow::getEnergyCost(int level) { return energyCostRamp4(level, 20); }
float SkillAncestralCall::getEnergyCost(int level) { return energyCostRamp4(level, 20); }
float SkillGroundPound::getEnergyCost(int level) { return energyCostRamp4(level, 4); }
float SkillMultiFire::getEnergyCost(int level) { return energyCostRamp4(level, 20); }
float SkillShock::getEnergyCost(int level) { return energyCostRamp4(level, 10); }
float SkillHarmTouch::getEnergyCost(int level) { return energyCostRamp4(level, 18); }
float SkillCharge::getEnergyCost(int level) { return energyCostRamp4(level, 20); }
float SkillHolyShield::getEnergyCost(int level) { return energyCostRamp4(level, 20); }
float SkillFireArrow::getEnergyCost(int level) { return energyCostRamp4(level, 20); }
float SkillExplodeArrow::getEnergyCost(int level) { return energyCostRamp4(level, 9); }
float SkillColdArrow::getEnergyCost(int level) { return energyCostRamp4(level, 20); }
float SkillDarkness::getEnergyCost(int level) { return energyCostRamp4(level, 1); }
float SkillEntangle::getEnergyCost(int level) { return energyCostRamp4(level, 1); }
float SkillConeOfFrost::getEnergyCost(int level) { return energyCostRamp4(level, 1); }
float SkillShieldBash::getEnergyCost(int level) { return energyCostRamp4(level, 0); }

int SkillBlessed::getSkillPointCost(int level) { return 1; }
int SkillBlindingLight::getSkillPointCost(int level) { return 1; }
int SkillDiseaseShield::getSkillPointCost(int level) { return 1; }
int SkillFireWeapons::getSkillPointCost(int level) { return 1; }
int SkillHolyStrike::getSkillPointCost(int level) { return 1; }
int SkillConeOfFire::getSkillPointCost(int level) { return 1; }
int SkillDarkness::getSkillPointCost(int level) { return level * 3; }
int SkillDismissUndead::getSkillPointCost(int level) { return 1; }
int SkillSummonSkeleton::getSkillPointCost(int level) { return 1; }
int SkillRegeneration::getSkillPointCost(int level) { return 1; }
int SkillFireFlares::getSkillPointCost(int level) { return 1; }
int SkillHammerOfWrath::getSkillPointCost(int level) { return 1; }
int SkillRepulseUndead::getSkillPointCost(int level) { return 1; }
int SkillDiseaseBolt::getSkillPointCost(int level) { return 1; }
int SkillColdWeapons::getSkillPointCost(int level) { return 1; }
int SkillUndeadShield::getSkillPointCost(int level) { return 1; }
int SkillLightningWeapons::getSkillPointCost(int level) { return 1; }
int SkillRiposte::getSkillPointCost(int level) { return 1; }
int SkillDiseaseTrail::getSkillPointCost(int level) { return 1; }
int SkillPoisonRain::getSkillPointCost(int level) { return 1; }
int SkillFireStorm::getSkillPointCost(int level) { return 1; }
int SkillWizardBeam::getSkillPointCost(int level) { return 1; }

float SkillLifeTap::getEnergyCost(int level)
{
    tweekRank(level, 1);
    return 0.0f;
}

void SkillBlessed::getRankDescription(unsigned short *buf, int level)
{
    int v = evaluateRampAtRank(0, level);
    usprintf(buf, textGetString("blessed_rankdesc"), (float)v, 0, 0, 0, 0, 0, 0, 0);
}

void SkillRegeneration::getRankDescription(unsigned short *buf, int level)
{
    int v = getRegenAmount(level);
    usprintf(buf, textGetString("regeneration_rankdesc"), (float)v, 0, 0, 0, 0, 0, 0, 0);
}

void SkillLifeTap::getRankDescription(unsigned short *buf, int level)
{
    int a = evaluateRampAtRank(0, level);
    int b = evaluateRampAtRank(1, level);
#ifdef FAYDARK_PC
    b = lifeTapAmount(b, level, spellReaderHealth());
#endif
    usprintf(buf, textGetString("lifetap_rankdesc"), (float)a, (float)b, 0, 0, 0, 0, 0, 0);
}

void SkillSummonSkeleton::getRankDescription(unsigned short *buf, int level)
{
    int a = evaluateRampAtRank(0, level);
#ifdef FAYDARK_PC
    a = skeletonPower(spellReader, a, level);
#endif
    int b = evaluateRampAtRank(1, level);
    usprintf(buf, textGetString("summonskeleton_rankdesc"), (float)a, (float)b, 0, 0, 0, 0, 0, 0);
}


void SkillRepulseUndead::getRankDescription(unsigned short *buf, int level)
{
    int a = spellDamage(evaluateRampAtRank(0, level), spellReader);
    int b = evaluateRampAtRank(1, level);
    usprintf(buf, textGetString("repulseundead_rankdesc"), (float)a, (float)b, 0, 0, 0, 0, 0, 0);
}

void SkillCyclone::getRankDescription(unsigned short *buf, int level)
{
    int a = evaluateRampAtRank(0, level);
    int b = evaluateRampAtRank(1, level);
    int c = evaluateRampAtRank(2, level);
    usprintf(buf, textGetString("cyclone_rankdesc"), (float)a, (float)b, (float)c, 0, 0, 0, 0, 0);
}

void SkillCriticalHit::getRankDescription(unsigned short *buf, int level)
{
    int a = evaluateRampAtRank(0, level);
    int b = evaluateRampAtRank(1, level);
    int c = evaluateRampAtRank(2, level);
    usprintf(buf, textGetString("criticalhit_rankdesc"), (float)a, (float)c, (float)b, 0, 0, 0, 0, 0);
}


void SkillUndeadShield::getRankDescription(unsigned short *buf, int level)
{
    int a = evaluateRampAtRank(0, level);
    int b = evaluateRampAtRank(1, level);
    int c = evaluateRampAtRank(2, level);
    usprintf(buf, textGetString("undeadshield_rankdesc"), (float)a, (float)b, (float)c, 0, 0, 0, 0, 0);
}

// The word "enemy"/"enemies" is passed as a float argument too (its pointer value), as in retail.
void SkillRoot::getRankDescription(unsigned short *buf, int level)
{
    int a = evaluateRampAtRank(0, level);
    int b = evaluateRampAtRank(1, level);
    int c = evaluateRampAtRank(2, level);
    unsigned short *fmt = textGetString("root_rankdesc");
    unsigned short *word = getEnemyWord(a);
    usprintf(buf, fmt, (float)a, (float)TEXT_ARGUMENT(word), (float)b, (float)c, 0, 0, 0, 0);
}

void SkillConvertEnemy::getRankDescription(unsigned short *buf, int level)
{
    int a = evaluateRampAtRank(0, level);
    int b = evaluateRampAtRank(1, level);
    int c = evaluateRampAtRank(2, level);
    unsigned short *fmt = textGetString("convertenemy_rankdesc");
    unsigned short *word = getEnemyWord(a);
    usprintf(buf, fmt, (float)a, (float)TEXT_ARGUMENT(word), (float)b, (float)c, 0, 0, 0, 0);
}

void SkillConvertUndead::getRankDescription(unsigned short *buf, int level)
{
    int a = evaluateRampAtRank(0, level);
    int b = evaluateRampAtRank(1, level);
    int c = evaluateRampAtRank(2, level);
    unsigned short *fmt = textGetString("convertundead_rankdesc");
    unsigned short *word = getEnemyWord(a);
    usprintf(buf, fmt, (float)a, (float)TEXT_ARGUMENT(word), (float)b, (float)c, 0, 0, 0, 0);
}

void SkillClericRoot::getRankDescription(unsigned short *buf, int level)
{
    int a = evaluateRampAtRank(0, level);
    int b = evaluateRampAtRank(1, level);
    int c = evaluateRampAtRank(2, level);
    unsigned short *fmt = textGetString("clericroot_rankdesc");
    unsigned short *word = getEnemyWord(a);
    usprintf(buf, fmt, (float)a, (float)TEXT_ARGUMENT(word), (float)b, (float)c, 0, 0, 0, 0);
}

void SkillEntangle::getRankDescription(unsigned short *buf, int level)
{
    int a = evaluateRampAtRank(0, level);
    int b = evaluateRampAtRank(1, level);
    int c = evaluateRampAtRank(2, level);
    unsigned short *fmt = textGetString("entangle_rankdesc");
    unsigned short *word = getEnemyWord(a);
    usprintf(buf, fmt, (float)a, (float)TEXT_ARGUMENT(word), (float)b, (float)c, 0, 0, 0, 0);
}

void SkillFireArrow::getRankDescription(unsigned short *buf, int level)
{
    int a = spellDamage(evaluateRampAtRank(0, level), spellReader);
    int b = evaluateRampAtRank(1, level) / 12;
    int c = evaluateRampAtRank(2, level);
    usprintf(buf, textGetString("firearrow_rankdesc"), (float)a, (float)b, (float)c, 0, 0, 0, 0, 0);
}

void SkillColdArrow::getRankDescription(unsigned short *buf, int level)
{
    int a = spellDamage(evaluateRampAtRank(2, level), spellReader);
    int b = evaluateRampAtRank(1, level) / 12;
    int c = evaluateRampAtRank(3, level);
    usprintf(buf, textGetString("coldarrow_rankdesc"), (float)a, (float)b, (float)c, 0, 0, 0, 0, 0);
}

void SkillHarmTouch::getRankDescription(unsigned short *buf, int level)
{
    int lo, hi;
    getRampDamage(0, level, 0.2f, 0, &lo, &hi);
    lo = spellDamage(lo, spellReader);
    hi = spellDamage(hi, spellReader);
    int c = evaluateRampAtRank(1, level);
    usprintf(buf, textGetString("harmtouch_rankdesc"), (float)lo, (float)hi, (float)c, 0, 0, 0, 0, 0);
}

void SkillDarkness::getRankDescription(unsigned short *buf, int level)
{
    int a = evaluateRampAtRank(0, level);
    int d = evaluateRampAtRank(3, level);
    int lo, hi;
    getRampDamage(1, level, 0.2f, 0, &lo, &hi);
    lo = spellDamage(lo, spellReader);
    hi = spellDamage(hi, spellReader);
    usprintf(buf, textGetString("darkness_rankdesc"), (float)lo, (float)hi, (float)a, (float)d, 0, 0, 0, 0);
}

void SkillConeOfFrost::getRankDescription(unsigned short *buf, int level)
{
    int lo, hi;
    getRampDamage(0, level, 0.2f, 0, &lo, &hi);
    lo = spellDamage(lo, spellReader);
    hi = spellDamage(hi, spellReader);
    int b = evaluateRampAtRank(1, level);
    int c = evaluateRampAtRank(2, level);
    usprintf(buf, textGetString("coneoffrost_rankdesc"), (float)lo, (float)hi, (float)c, (float)b, 0, 0, 0, 0);
}

void SkillFrostStorm::getRankDescription(unsigned short *buf, int level)
{
    int lo, hi;
    getRampDamage(0, level, 0.2f, 0, &lo, &hi);
    lo = spellDamage(lo, spellReader);
    hi = spellDamage(hi, spellReader);
    int b = evaluateRampAtRank(1, level);
    int c = evaluateRampAtRank(2, level);
    usprintf(buf, textGetString("froststorm_rankdesc"), (float)lo, (float)hi, (float)b, (float)c, 0, 0, 0, 0);
}

// a + a * k, rounded to the nearest integer
static inline int scaleRound(int a, float k)
{
    float fa = a;
    float v = fa + fa * k;
    return v >= 0.0f ? (int)(v + 0.5f) : (int)(v - 0.5f);
}

void SkillDiseaseBolt::getRankDescription(unsigned short *buf, int level)
{
    int a = spellDamage(evaluateRampAtRank(0, level), spellReader);
    int b = evaluateRampAtRank(1, level);
    if (a && b)
        usprintf(buf, textGetString("diseasebolt_rankdesc2"), (float)a, (float)scaleRound(a, 0.2f), (float)b, 0, 0, 0, 0, 0);
    else
        usprintf(buf, textGetString("diseasebolt_rankdesc1"), (float)a, (float)scaleRound(a, 0.2f), 0, 0, 0, 0, 0, 0);
}

void SkillDiseaseTrail::getRankDescription(unsigned short *buf, int level)
{
    int a = spellDamage(evaluateRampAtRank(0, level), spellReader);
    int c = evaluateRampAtRank(1, level);
    if (c == 1)
        usprintf(buf, textGetString("diseasetrail_rankdesc1"), (float)a, (float)scaleRound(a, 0.2f), (float)c, 0, 0, 0, 0, 0);
    else
        usprintf(buf, textGetString("diseasetrail_rankdesc2"), (float)a, (float)scaleRound(a, 0.2f), (float)c, 0, 0, 0, 0, 0);
}

void SkillConeOfFire::getRankDescription(unsigned short *buf, int level)
{
    int a = spellDamage(evaluateRampAtRank(0, level), spellReader);
    int c = evaluateRampAtRank(1, level);
    usprintf(buf, textGetString("coneoffire_rankdesc"), (float)a, (float)scaleRound(a, 0.2f), (float)c, 0, 0, 0, 0, 0);
}

void SkillShockOfFire::getRankDescription(unsigned short *buf, int level)
{
    int a[4];
    getRampDamage(0, level, 0.2f, 0, &a[0], &a[1]);
    getRampDamage(1, level, 0.2f, 0, &a[2], &a[3]);
    for (int i = 0; i < 4; i++)
        a[i] = spellDamage(a[i], spellReader);
    int n = evaluateRampAtRank(2, level);
    if (n)
        usprintf(buf, textGetString("shockoffire_rankdesc2"), (float)a[0], (float)a[1], (float)a[2], (float)a[3], (float)n,
                 0, 0, 0);
    else
        usprintf(buf, textGetString("shockoffire_rankdesc"), (float)a[0], (float)a[1], 0, 0, 0, 0, 0, 0);
}

void SkillMultiFire::getRankDescription(unsigned short *buf, int level)
{
    int rank = tweekRank(level, 20);
    int a = evaluateRampAtRank(0, rank);
    int b = evaluateRampAtRank(2, rank);
    usprintf(buf, textGetString("multifire_rankdesc"), (float)b, (float)a, 0, 0, 0, 0, 0, 0);
}

float SkillLifeTap::getChance(int level)
{
    int rank = tweekRank(level, 1);
    return evaluateRampAtRank(0, rank) * 0.01f;
}

int SkillLifeTap::getAmount(int level)
{
    int rank = tweekRank(level, 1);
    return evaluateRampAtRank(1, rank);
}

int SkillRegeneration::getRegenAmount(int level) { return regeneration(evaluateRampAtRank(0, level), level); }

float SkillSummonSkeleton::getEnergyCost(int level) { return (level - 1) * 5.0f + 81.0f; }
float SkillHammerOfWrath::getEnergyCost(int level) { return (level - 1) * 4.0f + 48.0f; }
float SkillUndeadShield::getEnergyCost(int level) { return (level - 1) * 4.000025f + 41.0f; }
float SkillColdWeapons::getEnergyCost(int level) { return (level - 1) * 9.0f + 137.0f; }
float SkillDismissUndead::getEnergyCost(int level) { return (level - 1) * 5.000007f + 107.0f; }
float SkillPoisonRain::getEnergyCost(int level) { return (level - 1) * 12.0f + 222.0f; }
float SkillDiseaseBolt::getEnergyCost(int level) { return (level - 1) * 2.000013f + 9.0f; }
float SkillConeOfFire::getEnergyCost(int level) { return (level - 1) * 2.000002f + 42.0f; }
float SkillLightningWeapons::getEnergyCost(int level) { return (level - 1) * 9.0f + 102.0f; }
float SkillShockOfFrost::getEnergyCost(int level) { return (level - 1) * 3.000033f + 7.0f; }
float SkillDiseaseShield::getEnergyCost(int level) { return (level - 1) * 4.000017f + 43.0f; }
float SkillHolyStrike::getEnergyCost(int level) { return (level - 1) * 3.0f + 7.0f; }
float SkillRepulseUndead::getEnergyCost(int level) { return (level - 1) * 4.0f + 59.0f; }
float SkillBlindingLight::getEnergyCost(int level) { return (level - 1) * 2.999998f + 45.0f; }
float SkillDiseaseTrail::getEnergyCost(int level) { return (level - 1) * 2.999997f + 28.0f; }
float SkillFireFlares::getEnergyCost(int level) { return (level - 1) * 6.0f + 122.0f; }
float SkillFireStorm::getEnergyCost(int level) { return (level - 1) * 6.000005f + 120.0f; }
float SkillWizardBeam::getEnergyCost(int level) { return (level - 1) * 2.000008f + 22.0f; }
float SkillFireWeapons::getEnergyCost(int level) { return (level - 1) * 10.0f + 195.0f; }

int SkillShockOfFire::getLevelRequirement(int level) { return 15; }
int SkillBlessed::getLevelRequirement(int level) { return 8; }
int SkillLightningWeapons::getLevelRequirement(int level) { return 12; }
int SkillPoisonRain::getLevelRequirement(int level) { return 20; }
int SkillSummonSkeleton::getLevelRequirement(int level) { return 15; }
int SkillBash::getLevelRequirement(int level) { return 10; }
int SkillFireStorm::getLevelRequirement(int level) { return 20; }
int SkillConeOfFire::getLevelRequirement(int level) { return 28; }
int SkillRoot::getLevelRequirement(int level) { return 25; }
int SkillCriticalHit::getLevelRequirement(int level) { return 8; }
int SkillRangerCriticalHit::getLevelRequirement(int level) { return 10; }
int SkillRepulseUndead::getLevelRequirement(int level) { return 15; }
int SkillDismissUndead::getLevelRequirement(int level) { return 25; }
int SkillColdWeapons::getLevelRequirement(int level) { return 15; }
int SkillCyclone::getLevelRequirement(int level) { return 18; }
int SkillShockOfFrost::getLevelRequirement(int level) { return 1; }
int SkillFireFlares::getLevelRequirement(int level) { return 20; }
int SkillHealing::getLevelRequirement(int level) { return 8; }
int SkillShieldBash::getLevelRequirement(int level) { return 5; }
int SkillDiseaseTrail::getLevelRequirement(int level) { return 8; }
int SkillHammerOfWrath::getLevelRequirement(int level) { return 10; }
int SkillDiseaseBolt::getLevelRequirement(int level) { return 3; }
int SkillWizardBeam::getLevelRequirement(int level) { return 10; }
int SkillRiposte::getLevelRequirement(int level) { return 12; }
int SkillHolyStrike::getLevelRequirement(int level) { return 1; }
int SkillRegeneration::getLevelRequirement(int level) { return 5; }
int SkillBlindingLight::getLevelRequirement(int level) { return 15; }
int SkillDiseaseShield::getLevelRequirement(int level) { return 10; }
int SkillDarkness::getLevelRequirement(int level) { return level * 4; }
int SkillUndeadShield::getLevelRequirement(int level) { return 10; }
int SkillEntangle::getLevelRequirement(int level) { return 25; }
int SkillFireWeapons::getLevelRequirement(int level) { return 20; }
int SkillClericRoot::getLevelRequirement(int level) { return 20; }
int SkillShockOfFrost::getSkillPointCost(int level) { return 1; }


int SkillDiseaseBolt::canCast(Creature *c) { return 1; }
int SkillHolyStrike::canCast(Creature *c) { return 1; }
int SkillConeOfFire::canCast(Creature *c) { return 1; }
int SkillBlindingLight::canCast(Creature *c) { return 1; }
int SkillShockOfFrost::canCast(Creature *c) { return 1; }
int SkillPoisonRain::canCast(Creature *c) { return 1; }

// Constructors: the base Skill(maxRank, v) sets the rank limit and field 8; the derived class names itself.
// (Placed at the end of the file: constructors defined earlier changed the code of later functions in the build.)

SkillFireArrow::SkillFireArrow() : Skill(30, 8)
{
    name = "firearrow";
    flags = 0;
}

SkillColdArrow::SkillColdArrow() : Skill(30, 8)
{
    name = "coldarrow";
    flags = 0;
}

SkillPoisonArrow::SkillPoisonArrow() : Skill(30, 8)
{
    name = "poisonarrow";
    flags = 0;
}

SkillMultiFire::SkillMultiFire() : Skill(30, 8)
{
    name = "multifire";
    flags = 0;
}

SkillExplodeArrow::SkillExplodeArrow() : Skill(30, 8)
{
    name = "explodearrow";
    flags = 0;
}

SkillRiposte::SkillRiposte() : Skill(30, 3)
{
    name = "riposte";
    flags = 0;
}

SkillRegeneration::SkillRegeneration() : Skill(30, 3)
{
    name = "regeneration";
    flags = 0;
}

SkillLifeTap::SkillLifeTap() : Skill(30, 3)
{
    name = "lifetap";
    flags = 0;
}


SkillShock::SkillShock() : Skill(30)
{
    name = "shock";
    flags = 0;
    kind = 0;
}


SkillConeOfFrost::SkillConeOfFrost() : Skill(30, 1)
{
    name = "coneoffrost";
    flags = 0;
}

SkillConeOfFire::SkillConeOfFire() : Skill(30, 1)
{
    name = "coneoffire";
    flags = 0;
}

SkillWizardBeam::SkillWizardBeam() : Skill(30, 1)
{
    name = "wizardbeam";
    flags = 0;
}

// Skills with no extra fields set: both of the first two fields are zero.

SkillGroundPound::SkillGroundPound() : Skill(30)
{
    name = "groundpound";
    flags = 0;
    kind = 0;
}

// Sets the per-rank ramps: the first set ramp by ramp, then the second.
void SkillDiseaseBolt::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 0x17;
    rampRate[0] = 4.0f;
    rampLevel[1] = 5;
    rampBase[1] = 1;
    rampRate[1] = 0.333f;
    rampLevel2[0] = 1;
    rampBase2[0] = 2;
    rampRate2[0] = 2.000004f;
    rampLevel2[1] = 1;
    rampBase2[1] = 1;
    rampRate2[1] = 0.1f;
}

// Sets the per-rank ramps, ramp by ramp.
void SkillConvertUndead::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 1;
    rampRate[0] = 0.200001f;
    rampLevel[1] = 1;
    rampBase[1] = 0xF;
    rampRate[1] = 1.000996f;
    rampLevel[2] = 1;
    rampBase[2] = 0x28;
    rampRate[2] = 2.0f;
    rampLevel[4] = 1;
    rampBase[4] = 0x68;
    rampRate[4] = 4.999841f;
}

// Sets the per-rank ramps, ramp by ramp.
void SkillGroundPound::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 0x46;
    rampRate[0] = 9.999862f;
    rampLevel[1] = 1;
    rampBase[1] = 6;
    rampRate[1] = 0.999981f;
    rampLevel[2] = 10;
    rampBase[2] = 10;
    rampRate[2] = 2.999982f;
    rampLevel[3] = 10;
    rampBase[3] = 2;
    rampRate[3] = 0.25f;
    rampLevel[4] = 1;
    rampBase[4] = 0x1C;
    rampRate[4] = 2.999965f;
}

SkillCharge::SkillCharge() : Skill(30)
{
    name = "charge";
    flags = 0;
    kind = 0;
}

// Sets the per-rank ramps, ramp by ramp.
void SkillCharge::initRamps()
{
    rampLevel[0] = 1;
    rampBase[0] = 0x78;
    rampRate[0] = 9.999759f;
    rampLevel[1] = 10;
    rampBase[1] = 0x37;
    rampRate[1] = 2.99998f;
    rampLevel[2] = 10;
    rampBase[2] = 3;
    rampRate[2] = 1.330981f;
    rampLevel[3] = 8;
    rampBase[3] = 1;
    rampRate[3] = 0.332995f;
    rampLevel[4] = 1;
    rampBase[4] = 0x23;
    rampRate[4] = 2.99995f;
}

SkillDiseaseBolt::SkillDiseaseBolt() : Skill(30)
{
    name = "diseasebolt";
    flags = 0;
    kind = 0;
}

SkillDiseaseTrail::SkillDiseaseTrail() : Skill(30)
{
    name = "diseasetrail";
    flags = 0;
    kind = 0;
}

SkillDiseaseShield::SkillDiseaseShield() : Skill(30)
{
    name = "diseaseshield";
    flags = 0;
    kind = 0;
}

SkillDarkness::SkillDarkness() : Skill(30)
{
    name = "darkness";
    flags = 0;
    kind = 0;
}

SkillFireStorm::SkillFireStorm() : Skill(30)
{
    name = "firestorm";
    flags = 0;
    kind = 0;
}


SkillAncestralCall::SkillAncestralCall() : Skill(30, (char)1)
{
    name = "ancestralcall";
    kind = 0;
}

SkillFireFlares::SkillFireFlares() : Skill(30)
{
    name = "fireflares";
    flags = 0;
    kind = 0;
}

SkillBash::SkillBash() : Skill(30)
{
    name = "bash";
    flags = 0;
    kind = 0;
}

SkillBlessed::SkillBlessed() : Skill(30)
{
    name = "blessed";
    flags = 0;
    kind = 0;
}

SkillMinorHealing::SkillMinorHealing() : Skill(30)
{
    name = "minorhealing";
    flags = 0;
    kind = 0;
}

SkillRoot::SkillRoot() : Skill(30)
{
    name = "root";
    flags = 0;
    kind = 0;
}

SkillHolyStrike::SkillHolyStrike() : Skill(30)
{
    name = "holystrike";
    flags = 0;
    kind = 0;
}

SkillLightningWeapons::SkillLightningWeapons() : Skill(30)
{
    name = "lightningweapons";
    flags = 0;
    kind = 0;
}

SkillHealing::SkillHealing() : Skill(30)
{
    name = "healing";
    flags = 0;
    kind = 0;
}

SkillUndeadShield::SkillUndeadShield() : Skill(30)
{
    name = "undeadshield";
    flags = 0;
    kind = 0;
}

SkillShockOfFire::SkillShockOfFire() : Skill(30)
{
    name = "shockoffire";
    flags = 0;
    kind = 0;
}

SkillCriticalHit::SkillCriticalHit() : Skill(30)
{
    name = "criticalhit";
    flags = 0;
    kind = 0;
}

SkillHolyShield::SkillHolyShield() : Skill(30)
{
    name = "holyshield";
    flags = 0;
    kind = 0;
}

SkillFireWeapons::SkillFireWeapons() : Skill(30)
{
    name = "fireweapons";
    flags = 0;
    kind = 0;
}

SkillColdWeapons::SkillColdWeapons() : Skill(30)
{
    name = "coldweapons";
    flags = 0;
    kind = 0;
}

SkillFrostStorm::SkillFrostStorm() : Skill(30)
{
    name = "froststorm";
    flags = 0;
    kind = 0;
}

SkillHammerOfWrath::SkillHammerOfWrath() : Skill(30)
{
    name = "hammerofwrath";
    flags = 0;
    kind = 0;
}

SkillPoisonRain::SkillPoisonRain() : Skill(30)
{
    name = "poisonrain";
    flags = 0;
    kind = 0;
}

SkillSummonSkeleton::SkillSummonSkeleton() : Skill(30)
{
    name = "summonskeleton";
    flags = 0;
    kind = 0;
}

SkillRangerCriticalHit::SkillRangerCriticalHit() : Skill(30)
{
    name = "rangercriticalhit";
    flags = 0;
    kind = 0;
}

SkillBlindingLight::SkillBlindingLight() : Skill(180)
{
    name = "blindinglight";
    kind = 0;
    flags = 0;
}


SkillConvertEnemy::SkillConvertEnemy() : Skill(600)
{
    name = "convertenemy";
    kind = 0;
    flags = 0;
}

SkillConvertUndead::SkillConvertUndead() : Skill(600)
{
    name = "convertundead";
    kind = 0;
    flags = 0;
}

SkillRepulseUndead::SkillRepulseUndead() : Skill(30)
{
    name = "repulseundead";
    flags = 0;
    kind = 0;
}

SkillEntangle::SkillEntangle() : Skill(30)
{
    name = "entangle";
    flags = 0;
    kind = 0;
}

SkillShieldBash::SkillShieldBash() : Skill(30)
{
    name = "shieldbash";
    flags = 0;
    kind = 0;
}

SkillDismissUndead::SkillDismissUndead() : Skill(30)
{
    name = "dismissundead";
    flags = 0;
    kind = 0;
}

SkillClericRoot::SkillClericRoot() : Skill(30)
{
    name = "clericroot";
    flags = 0;
    kind = 0;
}

SkillShockOfFrost::SkillShockOfFrost() : Skill(30)
{
    name = "shockoffrost";
    flags = 0;
    kind = 0;
}

void SkillFireWeapons::getRankDescription(unsigned short *buf, int level)
{
    int r0 = spellDamage(evaluateRampAtRank(0, level), spellReader);
    int r1 = evaluateRampAtRank(1, level);
    int r2 = evaluateRampAtRank(2, level);
    int r3 = spellDamage(evaluateRampAtRank(3, level), spellReader);
    float t;
    float y;
    if (!r2) {
        unsigned short *s = textGetString("fireweapons_rankdesc1");
        float x = (float)r0;
        t = x + x * 0.2f;
        if (t >= 0.0f)
            y = (float)(int)(t + 0.5f);
        else
            y = (float)(int)(t - 0.5f);
        usprintf(buf, s, x, y, (float)r1, 0, 0, 0, 0, 0);
        return;
    }
    {
        unsigned short *s = textGetString("fireweapons_rankdesc2");
        float x = (float)r0;
        float w;
        float h;
        t = x + x * 0.2f;
        if (t >= 0.0f)
            y = (float)(int)(t + 0.5f);
        else
            y = (float)(int)(t - 0.5f);
        w = (float)r3;
        t = w + w * 0.2f;
        if (t >= 0.0f)
            h = (float)(int)(t + 0.5f);
        else
            h = (float)(int)(t - 0.5f);
        usprintf(buf, s, x, y, (float)r1, (float)r2, w, h, 0, 0);
    }
}


void SkillColdWeapons::getRankDescription(unsigned short *buf, int level)
{
    int r0 = spellDamage(evaluateRampAtRank(0, level), spellReader);
    int r1 = evaluateRampAtRank(1, level);
    int r2 = evaluateRampAtRank(2, level);
    int r3 = spellDamage(evaluateRampAtRank(3, level), spellReader);
    float t;
    float y;
    if (!r2) {
        unsigned short *s = textGetString("coldweapons_rankdesc1");
        float x = (float)r0;
        t = x + x * 0.2f;
        if (t >= 0.0f)
            y = (float)(int)(t + 0.5f);
        else
            y = (float)(int)(t - 0.5f);
        usprintf(buf, s, x, y, (float)r1, 0, 0, 0, 0, 0);
        return;
    }
    {
        unsigned short *s = textGetString("coldweapons_rankdesc2");
        float x = (float)r0;
        float w;
        float h;
        t = x + x * 0.2f;
        if (t >= 0.0f)
            y = (float)(int)(t + 0.5f);
        else
            y = (float)(int)(t - 0.5f);
        w = (float)r3;
        t = w + w * 0.2f;
        if (t >= 0.0f)
            h = (float)(int)(t + 0.5f);
        else
            h = (float)(int)(t - 0.5f);
        usprintf(buf, s, x, y, (float)r1, (float)r2, w, h, 0, 0);
    }
}


void SkillLightningWeapons::getRankDescription(unsigned short *buf, int level)
{
    int r0 = spellDamage(evaluateRampAtRank(0, level), spellReader);
    int r1 = evaluateRampAtRank(1, level);
    int r2 = evaluateRampAtRank(2, level);
    int r3 = spellDamage(evaluateRampAtRank(3, level), spellReader);
    float t;
    float y;
    if (!r2) {
        unsigned short *s = textGetString("lightningweapons_rankdesc1");
        float x = (float)r0;
        t = x + x * 0.2f;
        if (t >= 0.0f)
            y = (float)(int)(t + 0.5f);
        else
            y = (float)(int)(t - 0.5f);
        usprintf(buf, s, x, y, (float)r1, 0, 0, 0, 0, 0);
        return;
    }
    {
        unsigned short *s = textGetString("lightningweapons_rankdesc2");
        float x = (float)r0;
        float w;
        float h;
        t = x + x * 0.2f;
        if (t >= 0.0f)
            y = (float)(int)(t + 0.5f);
        else
            y = (float)(int)(t - 0.5f);
        w = (float)r3;
        t = w + w * 0.2f;
        if (t >= 0.0f)
            h = (float)(int)(t + 0.5f);
        else
            h = (float)(int)(t - 0.5f);
        usprintf(buf, s, x, y, (float)r1, (float)r2, w, h, 0, 0);
    }
}

void ustrcpy(unsigned short *dst, unsigned short *src);

// The base skill has no rank text of its own: it copies a fixed string.
// The shield's damage, its +20% variant rounded, and the third value that chooses between the two texts.
void SkillDiseaseShield::getRankDescription(unsigned short *buf, int level)
{
    int x = spellDamage(evaluateRampAtRank(0, level), spellReader);
    int y = evaluateRampAtRank(1, level);
    int z = evaluateRampAtRank(2, level);
    float t;
    if (z == 1) {
        unsigned short *s = textGetString("diseaseshield_rankdesc1");
        float fx = (float)x;
        float r1;
        t = fx + fx * 0.2f;
        r1 = (float)(int)(t >= 0.0f ? t + 0.5f : t - 0.5f);
        usprintf(buf, s, fx, r1, (float)y, (float)z, 0, 0, 0, 0);
    } else {
        unsigned short *s = textGetString("diseaseshield_rankdesc2");
        float fx = (float)x;
        float r1;
        t = fx + fx * 0.2f;
        r1 = (float)(int)(t >= 0.0f ? t + 0.5f : t - 0.5f);
        usprintf(buf, s, fx, r1, (float)y, (float)z, 0, 0, 0, 0);
    }
}


SkillCyclone::SkillCyclone() : Skill(30, 0)
{
    name = "cyclone";
    flags = 1;
}


void SkillFireStorm::getRankDescription(unsigned short *buf, int level)
{
    int x = spellDamage(evaluateRampAtRank(0, level), spellReader);
    int y = evaluateRampAtRank(1, level);
    int z = evaluateRampAtRank(2, level);
    float t;
    if (z == 1) {
        unsigned short *s = textGetString("firestorm_rankdesc1");
        float fx = (float)x;
        float r1;
        t = fx + fx * 0.2f;
        r1 = (float)(int)(t >= 0.0f ? t + 0.5f : t - 0.5f);
        usprintf(buf, s, fx, r1, (float)y, (float)z, 0, 0, 0, 0);
    } else {
        unsigned short *s = textGetString("firestorm_rankdesc2");
        float fx = (float)x;
        float r1;
        t = fx + fx * 0.2f;
        r1 = (float)(int)(t >= 0.0f ? t + 0.5f : t - 0.5f);
        usprintf(buf, s, fx, r1, (float)y, (float)z, 0, 0, 0, 0);
    }
}



void SkillExplodeArrow::getRankDescription(unsigned short *buf, int level)
{
    int a = evaluateRampAtRank(2, level) / 12;
    int b = evaluateRampAtRank(1, level) / 12;
    int lo;
    int hi;
    getRampDamage(0, level, 0.2f, 0, &lo, &hi);
    lo = spellDamage(lo, spellReader);
    hi = spellDamage(hi, spellReader);
    usprintf(buf, textGetString("explodearrow_rankdesc"), (float)lo, (float)hi, (float)a, (float)b, 0, 0, 0, 0);
}
