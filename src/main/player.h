// The player character (unit main/Player), as far as the code decompiled so far reads it.
#ifndef PLAYER_H
#define PLAYER_H

#ifdef TYPEINFO_UNIT             // typeinfo1.cpp and the like: see there
#pragma interface
#endif
#include "creature.h"
#include "light.h"
#include "skillbase.h"
#include "spells.h"

struct Point3;
struct pad;

// A spell of the skill list (hotbar): its name and the skill it casts.
struct spellStruct {
    char name[0x20];            // 0x00: "newstyle" for the special attack
    short skill;                // 0x20: index into skills[]
};
extern Skill *skills[];         // the skills are in skill.h

#include "playerclass.h"

// The cached armour of one player in one pose/model slot (0x58 bytes); cache_007CB770 holds 10 slots of 4 players.
struct ArmorCache {
    void *mem;                  // 0x00: the memAlloc block holding the piece: its texture, then its model
    int size;                   // 0x04: the size of the block
    short loading;             // 0x08: the data is being read (0) or has been read and waits to be set up (1)
    short loaded;               // 0x0A: the cache holds the piece named below
    char name[0x40];            // 0x0C: the piece it holds
    int modelOffset;            // 0x4C: where the model starts in the block
    int retryDelay;             // 0x50: frames to wait before asking for a piece that could not be found again
    signed char isWeapon;       // 0x54: 1 for the slots 5-9 (the weapon caches), set when the cache is initialised
    signed char texIndex;       // 0x55: the texture index (player's texIndex + 1) this cache was built for
    signed char small;          // 0x56: whether it was built for the small characters
    char pad57;
};
extern ArmorCache cache_007CB770[10][4];
extern signed char coreForceSmallCharacters;
extern ArmorCache *cacheLoadCache;     // the cache that is being loaded
extern char cacheCdDone;
extern char *eqLumpHeader;
extern char *wLumpHeader;
void cacheEquipment(char *name, ArmorCache *c, _modelHeader **model, _texture **tex);
void playerInitArmorCache(void);
int playerCheckArmorCacheRaces(void);

// A named group of equipment (or weapons) of the tables eqFind searches: its entries are told apart by number.
struct EqEntry {                // 8 bytes; an item takes two: its texture, then its model
    short id;                   // 0x00
    short size;                 // 0x02: in 2 KB units
    int offset;                 // 0x04: where the piece starts in the cache file, in 2 KB units
};
struct EqGroup {                // 0xC bytes, as in eqcache.hdr
    FILE_POINTER(EqEntry) entries;  // 0x00
    FILE_POINTER(char) name;    // 0x04
    int count;                  // 0x08
};
extern EqGroup *eqGroup;
extern int nmEqGroups;
extern EqGroup *wGroup;
extern int nmWGroups;
EqEntry *eqFind(char *name, int weapon);
int playerGetFeatRank(int p, long long featId);
void playerRecomputeAbilityModifiers(void);
void playerSetFeatRank(int p, long long featId, int rank);

// The skill tree of a class (0xE08 bytes): 64 feats in the order of PlayerGold::featRank, then 8 bytes.
struct SkillTree {
    struct Node {               // 0x38 bytes
        char name[0x20];        // 0x00: the feat's name (empty ends a class's table)
        struct Props {          // 0x20
            unsigned char f20;  // 0x20: -1 for an unused node
            unsigned char f21;  // 0x21
            signed char level;  // 0x22: what getFeatCost goes by
            char pad23;
            float f24;          // 0x24
            long long featId;   // 0x28
        } props;
        int f30;                // 0x30
        char pad34[4];
    } nodes[64];
    char padE00[8];
};
extern SkillTree gSkillTree[5];
void playerGlobalInit(void);

struct AnimationHeader;
void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);
void animGlobalSync(AnimationState *a);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void gameFootstepSound(Point3 at, int surface, int a, int flags);

#endif
