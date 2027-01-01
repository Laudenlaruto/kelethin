// The class Player alone, for the files that cannot include player.h: that one names a few spells and skills of its own, which skill.h
// declares in full.
#ifndef PLAYERCLASS_H
#define PLAYERCLASS_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif

#include "creature.h"
#include "light.h"

struct pad;
struct spellStruct;

// What a player is doing. An enum of its own in retail: its stores do not alias the ints around them.
enum PlayerState {
    PLAYER_SHOOTING,
    PLAYER_ATTACKING,
    PLAYER_IDLE = 2,
    PLAYER_STUNNED,
    PLAYER_DEAD,
    PLAYER_SPECIAL_ATTACK = 5,
    PLAYER_CASTING = 6,
    PLAYER_BLOCKING = 8,
    PLAYER_CHARGING,
    PLAYER_GROUND_POUND = 10,
    PLAYER_EVADING = 11,
    PLAYER_WAR_CRY = 15,
    PLAYER_SITTING = 16
};

class Player : public Creature {
public:
    int slot;                   // 0x3C0: which player (index into player[])
    char released;              // 0x3C4: the arrow or thrown weapon has left his hand: what he holds is not drawn until the shot is over
    struct Slot3C8 {            // 0x18 bytes
        int f00;
        int f04;
        ListHead list;          // 0x08
        Point3 f0C;
    };
    struct Slots3C8 {           // the five are a class of their own: ~Player tests its address
        Slot3C8 slot[5];
    } slots3C8;                 // 0x3C8: ~Player destroys the list of each
    int actionFrame;            // 0x440: frameNm when what he does (`action`) began
    int attackMode;             // 0x444: 1 another blow is asked for (attack pressed again), 2 the slam (skill 37), 0 neither
    int cutShort;               // 0x448: ends the blow or the bash at once: the spell button was pressed again after a hit
    int wantsBlock;             // 0x44C: the block button is held and he can block
    unsigned char blowCount;    // 0x450: which blow of the series it is; with two weapons an odd one is the left hand's
    signed char lastAttackAnim; // 0x451: the attack animation that was played last (1-5)
    char cutPlayer;             // 0x452: made for a cut scene (the constructor's `cut`); his idle animation is looked up by name (resetPlayerAnimations)
    char idling;                // 0x453: an idle animation is playing
    char hidden;                // 0x454: the character was not drawn this frame
    float walkSpeed;            // 0x458: the speed of the last frame (it falls by 0.05 a frame at most)
    float walkBlend;            // 0x45C: how much of the walking animations is mixed in
    float blowTime;             // 0x460: seconds after which the blow is over
    signed char abilityBonus[6];    // 0x464: what each attribute of the character gives the creature: [1] points of energy regeneration,
                                    // [2] damage, [3] points of health regeneration
    char dropping;              // 0x46A: an item is on its way out of his inventory; no other till then
    char f46B;                  // 0x46B
    int f46C;                   // 0x46C
    unsigned char castStage;    // 0x470: how far the cast is: 0 not begun, 1 begun, 2 done
    unsigned char f471;         // 0x471: jumping or falling (a big splash; the move is a quarter faster)
    unsigned char inAir;        // 0x472: he has left the ground (state 7); the ground ends it
    unsigned char tookOff;      // 0x473: the leap's push up, its splash and its sound have been given
    unsigned char canEvade;     // 0x474
    unsigned char shotKind;     // 0x475: what the next shot is: 1, 2, 3, 5, 6 an archery skill, 7 thrown by hand, 0 a plain arrow (MissileWeapon's kind)
    unsigned char evadeTime;    // 0x476: frames the stick is still ignored while he evades (0x2F at first)
    signed char groundTime;     // 0x477: frames since he stood on the ground, counted down from 15
    spellStruct *shotSpell;     // 0x478: the spell (a PlayerGold::SkillSlot) that goes off with the shot
#ifdef PLAYER_RUN
    union {                     // 0x47C; retail reads the weapon's entry again after it is set (0x1980D8), as for a field of a union
        float attackDelay;      // seconds before the next attack may begin: 0.33 with a bow or nothing in the hand, else 0.15
        int attackDelayWord;
    };
#else                           // Player::clone copies it as a float
    float attackDelay;          // 0x47C: seconds before the next attack may begin: 0.33 with a bow or nothing in the hand, else 0.15
#endif
    unsigned char lastHit;      // 0x480: what the last move ran into (1, 2 walls or objects, 4 the ground)
    int f484[5];                // 0x484
    int spellSound;             // 0x498: the sound that lasts as long as the spell, -1 = none
    short f49C;                 // 0x49C
    short castDelay;            // 0x49E: frames before the next cast: the cooldown of the last one (castNewStyle)
    short idleFrames;           // 0x4A0: frames without a button; from `idleLimit` on he says something
    short idleLimit;            // 0x4A2: that many: a minute and more, another for each player
    short riseTime;             // 0x4A4: frames he still rises from the dead: no recall, no move, he glows
    ListHead sweepTargets;      // 0x4A8: whom the sweeping blow of the style dha (animSet 2, blowCount 3) has yet to strike
    Point2 walkVel;             // 0x4AC: the velocity the stick asked for
    float f4B4;                 // 0x4B4
    Light light4B8;             // 0x4B8
    Light light4F4;             // 0x4F4
    class Vehicle *vehicle;     // 0x530: the one he sits in (VehicleAddPassenger), 0 for none; no recall from it
    _modelHeader *modelHeader;  // 0x534: the character's model (attachment points)
    _modelHeader *hair;         // 0x538
    _modelHeader *beard;        // 0x53C
    _texture *bodyTexture;      // 0x540
    _texture *beardTexture;     // 0x544
    _texture *hairTexture;      // 0x548
    AnimationState anim54C;     // 0x54C (0x28 bytes)
    ListHead castSpell;         // 0x574: the spell that castNewStyle began, linked
    PlayerState action;         // 0x578: what he is doing (0x580 bytes: blockAlloc in playerRaisePlayer)

    GameObject *clone();
    void stun(int duration);                            // 0xD0 in the table
    int getSkillRank(int skill);                        // 0xE0: the rank of a skill of the character
    void setActiveChunks();                             // 0xC8: empty
    _modelHeader *getModel();                           // 0x80

    Player(Point3 pos, short heading, int slot, int extra);
    void castNewStyle(spellStruct *spell);
    void playerFindRandomAttackAnim(int type);
    void msg_hurt(float damage, GameObject *from, int kind);
    void playerBlockSparks(int kind);
    ~Player();
    void resurectEffect();
    int preCacheArmor();
    void msg_collision(GameObject *other);
    void dismount();
    int isEnemy(GameObject *other);
    int consumeEnergy(float cost);
    int outsideFrustum(Point3 *p);
    int clipVelocityToFrustum(Point3 *vel, int *planeMask);
    int playerIsAnimPlaying(char *name);
    void footFallSound();
    void playerNewQuickSpellToggle(struct pad *p);
    void runNewStyleSpells(struct pad *p);
    void playerEvadeHandler(struct pad *p);
    void setState(int state);
    void playerRegenerateHealth();
    void playerRegenerateEnergy();
    void playerNewQuickToggle(struct pad *p);
    void maybeDrawMultiPlayerMarkers();
    void playerRecomputeDamage(item::description *weapon, int flag);
    void playerPlayRandomIdle();
    void playerProcessEffectTimers();
    int playerAdvanceAnimation(float dt);
    int playerMove(int mode, struct pad *pd, Point3 *to);
    void drawAttachments(struct _drawRecord *rec, float halo);
    void playerItemScan(struct pad *p, int draw);
    void msg_draw();
    void msg_run();
    void playerDrawWeaponEffects(float f);
    void doSlamEffect(Creature *other);
    void drinkPotion(int a, int b, int c, int d);
    void playerFindTarget(float r);
    void playerDamageHandler();
    void playerAttackEnemy(GameObject *enemy, int unused, float weight, int extraFlags);
};

#endif
