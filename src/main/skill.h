// Spells and skills (main/SkillDiseaseWeapons). Layout is offset-exact for the fields touched so far.
#ifndef SKILL_H
#define SKILL_H

unsigned short *textGetString(char *name);
void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f,
              float g, float h);

class Creature;
class GameObject;
class Spell;
class Player;
struct ListHead;
struct Point3;

#include "skillbase.h"

class SkillDiseaseWeapons : public Skill { public: SkillDiseaseWeapons(); void initRamps(); };
class SkillPoisonWeapons : public Skill { public: SkillPoisonWeapons(); void initRamps(); };
class SkillHateBeam : public Skill { public: SkillHateBeam(); void initRamps(); };
class SkillBallOfHate : public Skill { public: SkillBallOfHate(); void initRamps(); };
class SkillDiseaseEffect : public Skill { public: SkillDiseaseEffect(); void initRamps(); };
class SkillHateEffect : public Skill { public: SkillHateEffect(); void initRamps(); };
class SkillBlunt : public Skill { public: SkillBlunt(); int getLevelRequirement(int level); int getSkillPointCost(int level) { return level; } void getRankDescription(unsigned short *buf, int level); };
class SkillSlashing : public Skill { public: SkillSlashing(); int getLevelRequirement(int level); int getSkillPointCost(int level) { return level; } void getRankDescription(unsigned short *buf, int level); };
class SkillResistPoison : public Skill { public: SkillResistPoison(); int getLevelRequirement(int level); int getSkillPointCost(int level) { return level; } void getRankDescription(unsigned short *buf, int level); };

class SkillDodge : public Skill {
public:
    SkillDodge();
    void initRamps();
    void getRankDescription(unsigned short *buf, int level);
    float getEnergyCost(int level);
    float getDeflectionChance(int level);
};

class SkillMinorHealing : public Skill {
public:
    SkillMinorHealing();
    Spell *cast(int rank, Creature *c, Point3 at, short heading);
    void initRamps();
    void getRankDescription(unsigned short *buf, int level);
    float getEnergyCost(int level);
    int getLevelRequirement(int level);
    void *getIcon();
};

class SkillArchery : public Skill {
public:
    SkillArchery();
    void initRamps();
    void getRankDescription(unsigned short *buf, int level);
    float getEnergyCost(int level);
    float getDamageScale(int level);
};

// The vtable and the type_info of a class come out in the file with its first virtual function that is not inline, so the one that
// skilllevels.cpp defines stands first.
class SkillShockOfFire : public Skill { public: SkillShockOfFire(); float getEnergyCost(int level); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); void getRankDescription(unsigned short *buf, int level); int getLevelRequirement(int level); void *getIcon(); };
class SkillFrostStorm : public Skill { public: SkillFrostStorm(); float getEnergyCost(int level); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); void getRankDescription(unsigned short *buf, int level); void *getIcon(); };
class SkillBlessed : public Skill { public: SkillBlessed(); float getEnergyCost(int level); void initRamps(); void getRankDescription(unsigned short *buf, int level); int getLevelRequirement(int level); int getSkillPointCost(int level); Spell *cast(int rank, Creature *c, Point3 at, short heading); int canCast(Creature *c); void *getIcon(); };
class SkillLightningWeapons : public Skill { public: SkillLightningWeapons(); float getEnergyCost(int level); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); int getLevelRequirement(int level); int getSkillPointCost(int level); void getRankDescription(unsigned short *buf, int level); int canCast(Creature *c); void *getIcon(); };
class SkillPoisonRain : public Skill { public: SkillPoisonRain(); float getEnergyCost(int level); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); void getRankDescription(unsigned short *buf, int level); int canCast(Creature *c); int getLevelRequirement(int level); int getSkillPointCost(int level); };
class SkillSummonSkeleton : public Skill { public: SkillSummonSkeleton(); float getEnergyCost(int level); void initRamps(); void getRankDescription(unsigned short *buf, int level); int getLevelRequirement(int level); int getSkillPointCost(int level); Spell *cast(int rank, Creature *c, Point3 at, short heading); int canCast(Creature *c); void *getIcon(); };
class SkillBash : public Skill { public: SkillBash(); float getEnergyCost(int level); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); void getRankDescription(unsigned short *buf, int level); int getLevelRequirement(int level); int canCast(Creature *c); void *getIcon(); };
class SkillFireStorm : public Skill { public: SkillFireStorm(); float getEnergyCost(int level); void initRamps(); void getRankDescription(unsigned short *buf, int level); int canCast(Creature *c); Spell *cast(int rank, Creature *c, Point3 at, short heading); int getLevelRequirement(int level); int getSkillPointCost(int level); void *getIcon(); };
class SkillConeOfFire : public Skill { public: SkillConeOfFire(); float getEnergyCost(int level); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); int canCast(Creature *c); void getRankDescription(unsigned short *buf, int level); int getLevelRequirement(int level); int getSkillPointCost(int level); void *getIcon(); };
class SkillRoot : public Skill { public: SkillRoot(); float getEnergyCost(int level); void initRamps(); void getRankDescription(unsigned short *buf, int level); int getLevelRequirement(int level); Spell *cast(int rank, Creature *c, Point3 at, short heading); void *getIcon(); };
class SkillCriticalHit : public Skill { public: SkillCriticalHit(); float getEnergyCost(int level); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); void getRankDescription(unsigned short *buf, int level); int getLevelRequirement(int level); float getCriticalChance(Player *p, int level); int canCast(Creature *c); void *getIcon(); };
class SkillRangerCriticalHit : public Skill { public: SkillRangerCriticalHit(); float getEnergyCost(int level); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); void getRankDescription(unsigned short *buf, int level); int getLevelRequirement(int level); float getCriticalChance(Player *p, int level); int canCast(Creature *c); void *getIcon(); };
class SkillRepulseUndead : public Skill { public: SkillRepulseUndead(); float getEnergyCost(int level); void initRamps(); void getRankDescription(unsigned short *buf, int level); int getLevelRequirement(int level); int getSkillPointCost(int level); Spell *cast(int rank, Creature *c, Point3 at, short heading); void *getIcon(); };
class SkillDismissUndead : public Skill { public: SkillDismissUndead(); float getEnergyCost(int level); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); int getLevelRequirement(int level); int getSkillPointCost(int level); void getRankDescription(unsigned short *buf, int level); void *getIcon(); };
class SkillColdWeapons : public Skill { public: SkillColdWeapons(); float getEnergyCost(int level); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); int getLevelRequirement(int level); int getSkillPointCost(int level); void getRankDescription(unsigned short *buf, int level); int canCast(Creature *c); void *getIcon(); };
class SkillCyclone : public Skill { public: SkillCyclone(); float getEnergyCost(int level); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); void getRankDescription(unsigned short *buf, int level); int getLevelRequirement(int level); int canCast(Creature *c); void *getIcon(); };
class SkillShockOfFrost : public Skill { public: SkillShockOfFrost(); float getEnergyCost(int level); void initRamps(); void getRankDescription(unsigned short *buf, int level); Spell *cast(int rank, Creature *c, Point3 at, short heading); int canCast(Creature *c); int getLevelRequirement(int level); int getSkillPointCost(int level); void *getIcon(); };
class SkillFireFlares : public Skill { public: SkillFireFlares(); float getEnergyCost(int level); void getRankDescription(unsigned short *buf, int level); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); int getLevelRequirement(int level); int getSkillPointCost(int level); int canCast(Creature *c); void *getIcon(); };
class SkillHealing : public Skill { public: SkillHealing(); float getEnergyCost(int level); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); void getRankDescription(unsigned short *buf, int level); int getLevelRequirement(int level); void *getIcon(); };
class SkillShieldBash : public Skill { public: SkillShieldBash(); float getEnergyCost(int level); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); void getRankDescription(unsigned short *buf, int level); int getLevelRequirement(int level); int canCast(Creature *c); void *getIcon(); };
class SkillDiseaseTrail : public Skill { public: SkillDiseaseTrail(); float getEnergyCost(int level); void initRamps(); void getRankDescription(unsigned short *buf, int level); Spell *cast(int rank, Creature *c, Point3 at, short heading); int getLevelRequirement(int level); int getSkillPointCost(int level); int canCast(Creature *c); void *getIcon(); };
class SkillHammerOfWrath : public Skill { public: SkillHammerOfWrath(); float getEnergyCost(int level); Spell *cast(int rank, Creature *c, Point3 at, short heading); void initRamps(); void getRankDescription(unsigned short *buf, int level); int getLevelRequirement(int level); int getSkillPointCost(int level); int canCast(Creature *c); void *getIcon(); };
class SkillDiseaseBolt : public Skill { public: SkillDiseaseBolt(); float getEnergyCost(int level); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); int canCast(Creature *c); void getRankDescription(unsigned short *buf, int level); int getLevelRequirement(int level); int getSkillPointCost(int level); void *getIcon(); };
class SkillWizardBeam : public Skill { public: SkillWizardBeam(); float getEnergyCost(int level); void initRamps(); void getRankDescription(unsigned short *buf, int level); Spell *cast(int rank, Creature *c, Point3 at, short heading); int getLevelRequirement(int level); int getSkillPointCost(int level); void *getIcon(); };
class SkillRiposte : public Skill { public: SkillRiposte(); int getSkillPointCost(int level); Spell *cast(int rank, Creature *c, Point3 at, short heading); void initRamps(); void getRankDescription(unsigned short *buf, int level); int getLevelRequirement(int level); void handleCounter(Creature *attacker, Creature *victim, int rank); };
class SkillHolyStrike : public Skill { public: SkillHolyStrike(); float getEnergyCost(int level); void initRamps(); void getRankDescription(unsigned short *buf, int level); Spell *cast(int rank, Creature *c, Point3 at, short heading); int canCast(Creature *c); int getLevelRequirement(int level); int getSkillPointCost(int level); void *getIcon(); };
class SkillRegeneration : public Skill { public: SkillRegeneration(); int getSkillPointCost(int level); Spell *cast(int rank, Creature *c, Point3 at, short heading); void initRamps(); void getRankDescription(unsigned short *buf, int level); int getLevelRequirement(int level); int getRegenAmount(int level); };
class SkillBlindingLight : public Skill { public: SkillBlindingLight(); float getEnergyCost(int level); void initRamps(); void getRankDescription(unsigned short *buf, int level); Spell *cast(int rank, Creature *c, Point3 at, short heading); int canCast(Creature *c); int getLevelRequirement(int level); int getSkillPointCost(int level); void *getIcon(); };
class SkillDiseaseShield : public Skill { public: SkillDiseaseShield(); float getEnergyCost(int level); void initRamps(); void getRankDescription(unsigned short *buf, int level); Spell *cast(int rank, Creature *c, Point3 at, short heading); int getLevelRequirement(int level); int getSkillPointCost(int level); int canCast(Creature *c); void *getIcon(); };
class SkillDarkness : public Skill { public: SkillDarkness(); float getEnergyCost(int level); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); void getRankDescription(unsigned short *buf, int level); int getLevelRequirement(int level); int getSkillPointCost(int level); void *getIcon(); };
class SkillUndeadShield : public Skill { public: SkillUndeadShield(); float getEnergyCost(int level); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); void getRankDescription(unsigned short *buf, int level); int getLevelRequirement(int level); int getSkillPointCost(int level); int canCast(Creature *c); void *getIcon(); };
class SkillEntangle : public Skill { public: SkillEntangle(); float getEnergyCost(int level); void initRamps(); void getRankDescription(unsigned short *buf, int level); int getLevelRequirement(int level); Spell *cast(int rank, Creature *c, Point3 at, short heading); void *getIcon(); };
class SkillFireWeapons : public Skill { public: SkillFireWeapons(); float getEnergyCost(int level); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); int getLevelRequirement(int level); int getSkillPointCost(int level); void getRankDescription(unsigned short *buf, int level); int canCast(Creature *c); void *getIcon(); };
class SkillClericRoot : public Skill { public: SkillClericRoot(); float getEnergyCost(int level); void initRamps(); void getRankDescription(unsigned short *buf, int level); int getLevelRequirement(int level); Spell *cast(int rank, Creature *c, Point3 at, short heading); void *getIcon(); };
class SkillConvertEnemy : public Skill { public: SkillConvertEnemy();
    float getEnergyCost(int level); void getRankDescription(unsigned short *buf, int level);
    void initRamps();
    Spell *cast(int rank, Creature *c, Point3 at, short heading);
    void *getIcon();
};
class SkillConvertUndead : public Skill { public: SkillConvertUndead(); float getEnergyCost(int level); void initRamps(); void getRankDescription(unsigned short *buf, int level); int canCast(Creature *c); Spell *cast(int rank, Creature *c, Point3 at, short heading); void *getIcon(); };
class SkillPoisonArrow : public Skill { public: SkillPoisonArrow(); float getEnergyCost(int level); void initRamps(); void getRankDescription(unsigned short *buf, int level); Spell *cast(int rank, Creature *c, Point3 at, short heading); void *getIcon(); };
class SkillAncestralCall : public Skill { public: SkillAncestralCall(); float getEnergyCost(int level); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); void getRankDescription(unsigned short *buf, int level); int canCast(Creature *c); void *getIcon(); };
class SkillGroundPound : public Skill { public: SkillGroundPound(); float getEnergyCost(int level); void initRamps(); void getRankDescription(unsigned short *buf, int level); int canCast(Creature *c); Spell *cast(int rank, Creature *c, Point3 at, short heading); void *getIcon(); };
class SkillMultiFire : public Skill { public: SkillMultiFire(); float getEnergyCost(int level); void initRamps(); void getRankDescription(unsigned short *buf, int level); Spell *cast(int rank, Creature *c, Point3 at, short heading); void *getIcon(); };
class SkillShock : public Skill { public: SkillShock(); float getEnergyCost(int level); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); void getRankDescription(unsigned short *buf, int level); void *getIcon(); };
class SkillHarmTouch : public Skill { public: SkillHarmTouch(); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); void getRankDescription(unsigned short *buf, int level); float getEnergyCost(int level); void *getIcon(); };
class SkillCharge : public Skill { public: SkillCharge(); float getEnergyCost(int level); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); void getRankDescription(unsigned short *buf, int level); void *getIcon(); };
class SkillHolyShield : public Skill { public: SkillHolyShield(); float getEnergyCost(int level); Spell *cast(int rank, Creature *c, Point3 at, short heading); void initRamps(); void getRankDescription(unsigned short *buf, int level); void *getIcon(); };
class SkillFireArrow : public Skill { public: SkillFireArrow(); float getEnergyCost(int level); Spell *cast(int rank, Creature *c, Point3 at, short heading); void initRamps(); void getRankDescription(unsigned short *buf, int level); void *getIcon(); };
class SkillExplodeArrow : public Skill { public: SkillExplodeArrow(); float getEnergyCost(int level); void initRamps(); void getRankDescription(unsigned short *buf, int level); Spell *cast(int rank, Creature *c, Point3 at, short heading); void *getIcon(); };
class SkillColdArrow : public Skill { public: SkillColdArrow(); float getEnergyCost(int level); Spell *cast(int rank, Creature *c, Point3 at, short heading); void initRamps(); void getRankDescription(unsigned short *buf, int level); void *getIcon(); };
class SkillLifeTap : public Skill { public: SkillLifeTap(); float getEnergyCost(int level); Spell *cast(int rank, Creature *c, Point3 at, short heading); void initRamps(); void getRankDescription(unsigned short *buf, int level); float getChance(int level); int getAmount(int level); void *getIcon(); };
class SkillConeOfFrost : public Skill { public: SkillConeOfFrost(); float getEnergyCost(int level); void initRamps(); Spell *cast(int rank, Creature *c, Point3 at, short heading); void getRankDescription(unsigned short *buf, int level); void *getIcon(); };

unsigned short *getEnemyWord(int count);  // "enemy" / "enemies" (skill.cpp)

#ifdef SKILL_UNIT                // skill.cpp: the unit that has the inline functions
#include "skillunit.h"
#endif

#endif
