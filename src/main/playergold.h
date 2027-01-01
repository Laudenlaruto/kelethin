// What the game keeps for each of the four players beside the creature in the world: his character, his items, his skills (0x5DB0 bytes).
// Small on purpose: a file that reads player[] includes this instead of writing down a view of its own.
#ifndef PLAYERGOLD_H
#define PLAYERGOLD_H

#include "item.h"

class Creature;

struct questStruct {            // an entry of the quest log: its name, then its text
    char name[0x20];            // 0x00
    char text[0x20];            // 0x20
};

#ifdef FAYDARK_PC
// A pointer to the player's object that stays four bytes; it casts to the classes derived from Creature, as the original's plain pointer does.
struct PlayerObject : FilePointer<Creature> {
    using FilePointer<Creature>::operator=;
    template <class T> operator T *() const { return (T *)(Creature *)(at ? gameMemory + at : 0); }
    bool operator==(const Creature *p) const { return (Creature *)*this == p; }        // with 0
    bool operator!=(const Creature *p) const { return (Creature *)*this != p; }
    template <class T> bool operator==(T *p) const { return (Creature *)*this == p; }
    template <class T> bool operator!=(T *p) const { return (Creature *)*this != p; }
};
#else
typedef Creature *PlayerObject;
#endif

// One slot of the global `player[]` array (size 0x5DB0); only the fields used so far. A saved game holds it as it is (PlayerBytes), and so do the
// packets of a network game: its pointers stay four bytes.
// PC64: they point at objects of dataBlock and into player[] itself, so both arrays must lie in the block at gameMemory.
struct PlayerGold {
    char name[0x20];            // 0x00
    unsigned char look0;        // 0x20
    unsigned char look1;        // 0x21
    unsigned char look2;        // 0x22
    unsigned char look3;        // 0x23
    char savedLevel[0x20];      // 0x24: the level the character was saved in (the recall spell returns there)
    Point3 savedPos;            // 0x44: and where in it
    int charClass;              // 0x50: 4 = the class the named-item drops favour (see item::createNamedRandom)
    int texIndex;               // 0x54: which armour texture set the character wears (read as a word)
    char takenLevel;            // 0x58: the level whose points have been given out; behind `level` while a level-up waits (statsInit counts it up)
    signed char level;          // 0x59
    char pad05A[0x5C - 0x5A];
    int experience;             // 0x5C: against experienceTable (StatExperience)
    char pad060[0x78 - 0x60];
    int baseAttr[4];            // 0x78: the attributes before the gear (inventoryAdjustAbility raises them)
    char pad088[0x90 - 0x88];
    int attr[4];                // 0x90: attributes; half of [2] goes into the armour total (recomputePaperDollModifiers)
    char pad0A0[0xA8 - 0xA0];
    char f0A8;                  // 0xA8: playerInit sets it to 0xAA, as 0xE7 and 0x5DAE
    char pad0A9[0xAC - 0xA9];
    float hp;                   // 0xAC
    struct HpPair {
        union {
            float maxHp;        // 0xB0
            int maxHpBits;      // retail reads maxHp behind stores to int fields (0x1A1AA0 behind 0x1A1A90), as for a union
        };
        float healthPool;       // 0xB4: health still to be given back (by a potion), at healthPoolStep per frame
    };
    HpPair hpv __attribute__((aligned(8)));
    float healthPoolStep;       // 0xB8
    float energyPoolStep;       // 0xBC: energy.pool is paid out at this rate per frame
    struct Energy {             // 0xC0
        signed char perLevel;   // 0xC0: the class's energy per level (playerRecomputeAbilityModifiers)
        char pad01[3];
        float current;          // 0xC4: what spells and special attacks cost
        float max;              // 0xC8
        float pool;             // 0xCC: energy still to be given back, at poolStep per frame
    } energy;
    int attack;                 // 0xD0: the attack rating (playerRecomputeDamage)
    int damageMin;              // 0xD4: the damage the player does (playerRecomputeDamage)
    int damageMax;              // 0xD8
    int f0DC;                   // 0xDC
    float stunResistance;       // 0xE0: the gear's attribute 30 ("stunresistance" in item::create) / 100: how much less often a hit stuns him
    char f0E4;                  // 0xE4
    char f0E5;                  // 0xE5
    char f0E6;                  // 0xE6
    char f0E7;                  // 0xE7

    int gold;                   // 0xE8
    int skillPoints;            // 0xEC: points left to spend on feats and skills
    unsigned char abilityPoints;    // 0xF0: points left to spend on the attributes
    signed char statsPlayer;    // 0xF1: whose stats screen he sees (his own number), -1 for none
    char pointsSpent;           // 0xF2: 0 while points of a level-up are to be given out (stats screen), 1 when the last is spent
    signed char featRank[64];   // 0xF3: the rank of each feat of the class's skill tree (negative = not learned)
    char pad133;
    struct Carry {              // 0x134
        float weight;           // 0x134: carried weight
        float maxWeight;        // 0x138: what can be carried
    } carry;
    char pad13C[0x140 - 0x13C];
    long long learnedFeats;     // 0x140: the feats whose one-off bonus was given (givePlayerFeat)
    typedef item::list InventoryPage;
    InventoryPage pages[3];     // 0x148: weapons, armour, the rest

    // playerGetPotionsLeft reads an item through a view that starts 8 bytes before it, which keeps the +8 in the load
    // offsets instead of folding it into the base register.
    struct InvEntry {
        char pad00[8];
        item::description item;     // 0x08
    };
    InvEntry *invEntry(int page, int i) { return (InvEntry *)((char *)&pages[page].slots[i] - 8); }
    char pad3760[0x4560 - 0x3760];
    float f4560;                // 0x4560: not an int: playerInit clears it before the pointer behind it (0x1A1990)
    char pad4564[0x4568 - 0x4564];
    questStruct quests[64];     // 0x4568: the quest log of the character
    int questCount;             // 0x5568: how many quests are in the log
    int f556C;                  // 0x556C: playerInit sets it to -1
    PlayerObject creature;      // 0x5570
    int f5574[5];               // 0x5574: cleared when the player's object is destroyed
    FILE_POINTER(item::description) equipped[16];   // 0x5588: the worn and held items; [2] is the weapon (a bow, weaponKind 4, stops blocking),
                                        // footFallSound reads the flags of [4], else of [10]
    FILE_POINTER(item::description) weaponSets[4];  // 0x55C8: the held items of each weapon set, indexed by weaponSet
    struct SkillSlot {          // 0x68 bytes each: a special attack the player has learned
        char name[0x20];        // 0x00: "newstyle"
        short skill;            // 0x20: index into skills[], -1 = free
        short cooldown;         // 0x22: frames before the next cast (Player::castDelay)
        char active;            // 0x24
        signed char kind;       // 0x25: the low byte of the skill's kind
        short damageMin;        // 0x26: of the shot it gives
        short damageMax;        // 0x28
        char pad2A[2];
        float energyCost;       // 0x2C: what a cast takes; 999: it can only be cast with full energy
        short haloColor[4];     // 0x30: of the halo round the caster
        short lightColor[4];    // 0x38: of the light he gives while he casts
        float lightInc;         // 0x40: how fast that light grows
        char pad44[4];
        long long feat;         // 0x48: the feat that gives the slot (the rows of givePlayerFeat's table)
        int f50[4];             // 0x50
        int f60;                // 0x60
        char pad64[4];
    } skillSlots[15];           // 0x55D8
    int figureYaw;              // 0x5BF0: how far his figure on the inventory screen is turned (right stick)
    float blockTime;            // 0x5BF4: seconds, counted down while the player blocks
    short spellHand;            // 0x5BF8: which of the two quick spells was asked for last
    char pad5BFA[2];
    int quickSpellStep;         // 0x5BFC: -1 / 1 when a quick-spell button asked for the previous / next spell
    int f5C00;                  // 0x5C00
    int f5C04;                  // 0x5C04
    int quickSpellScroll;       // 0x5C08: how far the quick spell menu has been scrolled
    float quickSpellShown;      // 0x5C0C: frames the quick spell menu stays up
    int quickSpellFade;         // 0x5C10: what the menu's alpha changes by, in fours: 4 fading in, -1 fading out
    signed char weaponSet;      // 0x5C14: which weapon set is active
    signed char weaponToggle;   // 0x5C15: the weapon set is to be changed (set by the toggle button, cleared in states 8 and 11)
    char f5C16;                 // 0x5C16
    char pad5C17;
    int spellButtons;           // 0x5C18: the pad buttons that hold a special attack
    union {
        struct {
            char f5C1C;         // 0x5C1C
            char f5C1D;         // 0x5C1D
        };
        signed char quickSpell[2];  // 0x5C1C: the two quick spells
    };
    signed char animSet;        // 0x5C1E: which group of 13 animations the player uses (the weapon style)
    char pad5C1F;
    struct WeaponEffect {       // the weapon effect state of a hand (0x40 bytes)
        char pad00[0x3D];
        signed char hitKind;    // 0x3D: how the last hit landed (0 normal, 1-3 on a stunned, frozen or held enemy)
        signed char phase;      // 0x3E: 5 after an attack
        char pad3F;
    } weaponEffect[2];          // 0x5C20: the main hand, then the off hand
    struct SkillRank {          // the learned skills end with an id of -1
        short id;
        short rank;
    } skills[64];               // 0x5CA0
    struct Blank {              // 0x5DA0: frames left
        unsigned char busy;     // the controls stay blanked after he left a menu (retail's debug text: "Set player %d to busy=%d, countdown=%d");
                                // when it ends, the bit 0x400000 of the player's flags goes
        unsigned char leaveVehicle;     // he stays in the vehicle (Vehicle::msg_run)
        unsigned short zonePrevent;     // 0x5DA2: set to 900 by a script
        char pad04[10];
        char f5DAE;             // playerInit sets it to 0xAA
    } blank;
};

typedef item::list ItemPage;    // a page of the inventory

extern PlayerGold player[];
struct playerStruct : PlayerGold {};    // PlayerGold under the name retail's mangled functions give it

#endif
