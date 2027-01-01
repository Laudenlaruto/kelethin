// The spells that the skills cast (one unit main/Skill... for each). Spell itself is in spell.h.
// A destructor is declared where the game has one that was written out; the others are the compiler's. Helpers that the game has only
// inlined (a random point, say) are not members: they are inline functions of the file that uses them, or in insphere.h.
#ifndef SPELLS_H
#define SPELLS_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif

#include "spell.h"
#include "lightstruct.h"

class GameObject;
class Player;
struct AnimationHeader;

// The charge of the player's special attack.
class SpellCharge : public Spell {
public:
    char pad18[0x1C - 0x18];
    int trail[10];              // 0x1C
    unsigned int startFrame;    // 0x44
    int hit;                    // 0x48: it ran into something
    Light light;                // 0x4C
    SpellCharge(int rank, Creature *caster, Skill *skill);
    virtual ~SpellCharge();
    virtual void run(Point3 p, short heading);
    void hitSomething(GameObject *other);
    float getYawScale();
};

class SpellDiseaseTrail : public Spell {
public:
    ListHead trail;             // 0x18: the DiseaseTrail objects laid so far
    Point3 at;                  // 0x1C
    int pad28;
    float end;                  // 0x2C: frameNm + 180 when it was made
    SpellDiseaseTrail(Point3 at, int rank, Creature *caster, Skill *skill);
    virtual void run(Point3 p, short heading);
};

class SpellDiseaseShield : public Spell {
public:
    Point3 dirs[16];            // 0x18: where the sparks sit, relative to the caster
    Point3 vels[16];            // 0xD8
    Point3 at;                  // 0x198: where the caster was a frame ago
    int frames;                 // 0x1A4: the frame the shield ends on
    int radius;                 // 0x1A8
    float grown;                // 0x1AC: the radius it has reached, half a unit more each frame
    SpellDiseaseShield(int rank, Creature *caster, Skill *skill);
    virtual void run(Point3 p, short heading);
};

// The illness of a creature.
class SpellDiseaseEffect : public Spell {
public:
    ListHead owner;             // 0x18: who cast it
    Point3 dirs[16];            // 0x1C
    Point3 vels[16];            // 0xDC
    Creature *victim;           // 0x19C: who is ill
    int endFrame;               // 0x1A0
    int seconds;                // 0x1A4: how long it lasts
    int power;                  // 0x1A8: the rank
    Skill *diseaseSkill;        // 0x1AC
    SpellDiseaseEffect(int seconds, int rank, Creature *c, GameObject *target, Skill *skill);
    virtual void run(Point3 p, short heading);
};

class SpellConvertEnemy : public Spell {
public:
    ListHead victims;           // 0x18
    int startFrame;             // 0x1C
    int particles[20];          // 0x20: a particle system for each of them
    unsigned short angle;       // 0x70
    float time;                 // 0x74: how long it lasts already
    SpellConvertEnemy(int rank, Creature *caster, Skill *skill);
    virtual void run(Point3 p, short heading);
};

class SpellConvertUndead : public Spell {
public:
    ListHead victims;           // 0x18
    int particles[20];          // 0x1C: a particle system for each of them
    int startFrame;             // 0x6C
    unsigned short angle;       // 0x70
    float time;                 // 0x74: how long it lasts already
    SpellConvertUndead(int rank, Creature *caster, Skill *skill);
    virtual void run(Point3 p, short heading);
};

class SpellCyclone : public Spell {
public:
    ListHead victims;           // 0x18
    Light light;                // 0x1C
    int lightFrame;             // 0x58: when the light was lit
    int ending;                 // 0x5C: the last swing of the animation has begun
    int over;                   // 0x60: nothing more to do
    short angle;                // 0x64: where the curve starts
    short topAngle;             // 0x66: where it ends
    float left;                 // 0x68: seconds left
    Point3 base;                // 0x6C: the foot of the cyclone
    AnimationHeader *anim;      // 0x78
    SpellCyclone(int rank, Creature *caster, Skill *skill);
    virtual void run(Point3 p, short heading);
    void runEffect(Point3 at);
};

// Changes the damage of the player's next hit.
class SpellHarmTouch : public Spell {
public:
    float left;                 // 0x18: seconds the glow lasts
    SpellHarmTouch(int rank, Creature *caster, Skill *skill);
    virtual void run(Point3 p, short heading);
    void attack(GameObject *target, int *minDamage, int *maxDamage);
};

// Fire flares that circle round the caster.
class SpellFireFlares : public Spell {
public:
    ListHead flares;            // 0x18: the FireFlares thrown so far
    Creature *thrower;          // 0x1C
    int power;                  // 0x20
    Skill *flareSkill;          // 0x24
    int endFrame;               // 0x28
    Light light;                // 0x2C
    int ringRadius;             // 0x68
    int turn;                   // 0x6C: how far each flare turns per frame
    int ringSpread;             // 0x70: how far the flares have spread (grows to ringRadius)
    int sound;                  // 0x74
    SpellFireFlares(int rank, Creature *caster, Point3 at, Skill *skill);
    virtual ~SpellFireFlares();
    virtual void run(Point3 p, short heading);
};

class SpellBash : public Spell {
public:
    int hit;                    // 0x18: the blow has landed
    int struck;                 // 0x1C: the animation has reached its strike
    int f20;
    Creature *target;           // 0x24
    SpellBash(int rank, Creature *caster, Skill *skill);
    virtual void run(Point3 p, short heading);
    virtual int canQueue();                             // 0x20: the player may ask for the next one
    void doEffect();
};

class SpellShieldBash : public Spell {
public:
    int hit;                    // 0x18: the blow has landed
    int struck;                 // 0x1C: the animation has reached its strike
    int f20;
    Creature *target;           // 0x24
    SpellShieldBash(int rank, Creature *caster, Skill *skill);
    virtual void run(Point3 p, short heading);
    virtual int canQueue();                             // 0x20
    void doEffect();
};

// Six orbs around the caster, and he regenerates.
class SpellBlessed : public Spell {
public:
    Point3 orbs[6];             // 0x18: x = the angle around the caster, y = how far off his side, z = how high
    Point3 speeds[6];           // 0x60
    Point3 casterPos;           // 0xA8
    int expires;                // 0xB4
    char padB8[0xC0 - 0xB8];
    Light light;                // 0xC0
    SpellBlessed(int rank, Creature *caster, Skill *skill);
    virtual ~SpellBlessed();
    virtual void run(Point3 p, short heading);
    int getRegenAmount();
};

// Heals the casting player a little every frame for 1.5 seconds, glowing green meanwhile.
class SpellMinorHealing : public Spell {
public:
    Player *target;             // 0x18: the player healed
    float age;                  // 0x1C: seconds since the cast
    float healPerFrame;         // 0x20
    SpellMinorHealing(int rank, Creature *caster, Skill *skill);
    virtual void run(Point3 p, short heading);
};

class SpellHealing : public Spell {
public:
    Player *target;             // 0x18: the player healed
    float age;                  // 0x1C: seconds since the cast
    float healPerFrame;         // 0x20
    int particles;              // 0x24: the particle system id
    SpellHealing(int rank, Creature *caster, Skill *skill);
    virtual void run(Point3 p, short heading);
};

// Raises the damage of the players in its aura.
class SpellAncestralCall : public Spell {
public:
    Player *target;             // 0x18: who called
    float time;                 // 0x1C: seconds since the call
    float duration;             // 0x20
    float radiusSq;             // 0x24
    int startFrame;             // 0x28
    int lightning[3];           // 0x2C: the bolts that come down, 0 = not yet
    char pad38[0x7C - 0x38];
    int called;                 // 0x7C: the animation is over
    int particles;              // 0x80: the particle system
    SpellAncestralCall(int rank, Creature *caster, Skill *skill);
    virtual void run(Point3 p, short heading);
    int posInAura(Point3 *p, float *boost, float *unused);
    float getDamageScale();
    float getAttackSpeedScale();
    void runEffect(Player *p);
};

class SpellSummonSkeleton : public Spell {
public:
    ListHead skeleton;          // 0x18
    SpellSummonSkeleton(int rank, Creature *caster, Skill *skill, Creature *minion);
    virtual void run(Point3 p, short heading);
};

class SpellLightningWeapons : public Spell {
public:
    int endFrame;               // 0x18
    int radius;                 // 0x1C: the players in it are shocked (0: only the caster)
    int shockEnd;               // 0x20: the frame the caster stops shocking on
    SpellLightningWeapons(int rank, Creature *caster, Skill *skill);
    virtual void run(Point3 p, short heading);
};

class SpellFireWeapons : public Spell {
public:
    int endFrame;               // 0x18
    int radius;                 // 0x1C: the players in it are affected (0: only the caster)
    Light light;                // 0x20
    int startFrame;             // 0x5C
    SpellFireWeapons(int rank, Creature *caster, Skill *skill);
    virtual ~SpellFireWeapons();
    virtual void run(Point3 p, short heading);
};

class SpellColdWeapons : public Spell {
public:
    int endFrame;               // 0x18
    int radius;                 // 0x1C: the players in it are chilled (0: only the caster)
    int frostEnd;               // 0x20: the frame the caster stops shedding frost on
    SpellColdWeapons(int rank, Creature *caster, Skill *skill);
    virtual void run(Point3 p, short heading);
};

class SpellRoot : public Spell {
public:
    float age;                  // 0x18: seconds since the cast
    int phase;                  // 0x1C: 0 casting, 1 holding
    int length;                 // 0x20: seconds the root holds
    int particles;              // 0x24: the particle system id
    SpellRoot(int rank, Creature *caster, Skill *skill);
    virtual ~SpellRoot();
    virtual void run(Point3 p, short heading);
};

class SpellClericRoot : public Spell {
public:
    float age;                  // 0x18: seconds since the cast
    int phase;                  // 0x1C: 0 casting, 1 holding
    int length;                 // 0x20: seconds the root holds
    int particles;              // 0x24: the particle system id
    SpellClericRoot(int rank, Creature *caster, Skill *skill);
    virtual ~SpellClericRoot();
    virtual void run(Point3 p, short heading);
};

class SpellEntangle : public Spell {
public:
    float age;                  // 0x18: seconds since the cast
    int phase;                  // 0x1C: 0 casting, 1 holding
    int length;                 // 0x20: seconds the root holds
    int particles;              // 0x24: the particle system id
    SpellEntangle(int rank, Creature *caster, Skill *skill);
    virtual ~SpellEntangle();
    virtual void run(Point3 p, short heading);
};

class SpellCriticalHit : public Spell {
public:
    float age;                  // 0x18: seconds since the cast
    Light light;                // 0x1C
    int particles;              // 0x58: the particle system id
    SpellCriticalHit(int rank, Creature *caster, Skill *skill);
    virtual void run(Point3 p, short heading);
    void runEffect(Creature *c);
};

class SpellRangerCriticalHit : public Spell {
public:
    float age;                  // 0x18: seconds since the cast
    Light light;                // 0x1C
    int particles;              // 0x58: the particle system id
    SpellRangerCriticalHit(int rank, Creature *caster, Skill *skill);
    virtual void run(Point3 p, short heading);
    void runEffect(Creature *c);
};

// Takes a share of the damage the player receives out of the player's mana.
class SpellHolyShield : public Spell {
public:
    float age;                  // 0x18: seconds since the cast
    float flashWait;            // 0x1C: no new flash of light before this has run out
    float duration;             // 0x20: seconds it lasts
    int particles;              // 0x24: the particle system id
    SpellHolyShield(int rank, Creature *caster, Skill *skill);
    virtual void run(Point3 p, short heading);
    float manaAbsorbOnHit();
};

class SpellConeOfFrost : public Spell {
public:
    Light light;                // 0x18
    int sound;                  // 0x54: the cast sound
    SpellConeOfFrost(int rank, Creature *caster, Skill *skill);
    virtual ~SpellConeOfFrost();
    virtual void run(Point3 p, short heading);
};

class SpellConeOfFire : public Spell {
public:
    Light light;                // 0x18
    int sound;                  // 0x54: the cast sound
    SpellConeOfFire(int rank, Creature *caster, Skill *skill);
    virtual ~SpellConeOfFire();
    virtual void run(Point3 p, short heading);
};

class SpellHammerOfWrath : public Spell {
public:
    ListHead victims;           // 0x18
    SpellHammerOfWrath(int rank, Creature *caster, Skill *skill, GameObject *target);
    virtual void run(Point3 p, short heading);
};

class SpellWizardBeam : public Spell {
public:
    char f18;                   // 0x18
    char started;               // 0x19
    char armsStarted;           // 0x1A
    int trailA;                 // 0x1C: the beam, and the two strands around it
    int trailB;                 // 0x20
    int trailC;                 // 0x24
    Point3 body[6];             // 0x28: the points of the beam, from the caster
    Point3 bodyVel[6];          // 0x70
    int nm;                     // 0xB8: how many arms
    int trailD[6];              // 0xBC
    int trailE[6];              // 0xD4
    Point3 arm[6][4];           // 0xEC: the points of each arm, from the target
    Point3 armVel[6][4];        // 0x20C
    float ramp[6];              // 0x32C: how long a step of each arm is
    float armStep;              // 0x344
    float step;                 // 0x348: how long a step of the beam is
    float restStep;             // 0x34C
    struct { int trail; int v; } bolt[5];       // 0x350: the rings running along the beam, and the frame each began
    unsigned int color;         // 0x378
    int trailF;                 // 0x37C
    SpellWizardBeam(int rank, Creature *caster, Skill *skill);
    virtual ~SpellWizardBeam();
    virtual void run(Point3 p, short heading);
};

class SpellBlindingLight : public Spell {
public:
    int endFrame;               // 0x18: the frame the light fades
    Creature *attacker;         // 0x1C: who cast it; Spell::caster is the blinded creature
    SpellBlindingLight(int rank, Creature *attacker, Creature *victim, Skill *skill);
    virtual void run(Point3 p, short heading);
};

class SpellPlanarSteelEffect : public Spell {
public:
    short angle[2];             // 0x18: where the two orbs are
    short height;               // 0x1C: of the orbs; they sink
    int burst;                  // 0x20: they have reached the ground
    int endFrame;               // 0x24
    char pad28[8];
    Light light;                // 0x30
    SpellPlanarSteelEffect(int rank, Creature *caster, Skill *skill);
    virtual ~SpellPlanarSteelEffect();
    virtual void run(Point3 p, short heading);
};

class SpellHornOmenEffect : public Spell {
public:
    int endFrame;               // 0x18
    int particles;              // 0x1C: the particle system id
    SpellHornOmenEffect(int rank, Creature *caster, Skill *skill);
    virtual ~SpellHornOmenEffect();
    virtual void run(Point3 p, short heading);
};

// The hate spell on a creature: remembers its victim and the object that cast it, and ends after `seconds`.
class SpellHateEffect : public Spell {
public:
    ListHead target;            // 0x18
    ListHead source;            // 0x1C
    int endFrame;               // 0x20
    int seconds;                // 0x24
    int power;                  // 0x28
    Skill *hateSkill;           // 0x2C
    SpellHateEffect(int seconds, int power, Creature *c, GameObject *target, Skill *skill);
    virtual void run(Point3 p, short heading);
};

// The shield on the player: a pulsing light and glow, and every half second the creatures around get the secondary spell.
class SpellUndeadShield : public Spell {
public:
    int frames;                 // 0x18: the frame the spell ends on
    int power;                  // 0x1C: radius the secondary spell is cast in
    Light light;                // 0x20
    int particles;              // 0x5C: the particle system id
    int sound;                  // 0x60
    SpellUndeadShield(int rank, Creature *caster, Skill *skill);
    virtual ~SpellUndeadShield();
    virtual void run(Point3 p, short heading);
    void handleShieldHit(Player *p, Creature *victim, int scale);
};

// The spell a creature under the Undead Shield casts on whoever hits the shielded player.
class SpellSecondaryUndeadShield : public Spell {
public:
    int frames;                 // 0x18: the frame the spell ends on
    int power;                  // 0x1C: scales the damage of the shield's hit
    int particles;              // 0x20: the particle system id
    SpellSecondaryUndeadShield(int p, float seconds, Creature *caster);
    virtual ~SpellSecondaryUndeadShield();
    virtual void run(Point3 p, short heading);
    void handleShieldHit(Player *p, Creature *victim, int scale);
};

#endif
