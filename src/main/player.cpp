// Unit main/Player: the player character and the per-player data (skills, feats, ammunition, armor caches).
#include "../ptrint.h"
#include "net.h"
#include "item.h"
#include "player.h"
#include "skill.h"
#include "pad.h"
#include "inventory.h"
#include "attributeset.h"
#include "balance.h"

#include "autoprop.h"
      // only declared so that typeid() can name it

extern int weaponToggleButton[4];
extern int blockButton[4];

extern float lightIntensity[];          // per player: the glow of the spell effect and how fast it changes
extern float lightInc[];
extern int spellAlpha[];                // the effect's opacity
extern int spellAlphaInc[];

void playerClearSpellEffect(void)
{
    for (int i = 0; i < nmPlayers; i++) {
        lightIntensity[i] = 0;
        lightInc[i] = 0;
        spellAlpha[i] = 0;
        spellAlphaInc[i] = 0;
    }
}

void playerPlaySound(int slot, int sound);
void gameBuildCollisionPlanes(Point3 *p);
float distanceToPlane(Point3 *a, Point3 *b, Point3 *c);
extern Point3 gameFlatCollidePoints[];      // the four planes of the view frustum, as points and normals
extern Point3 gameFlatCollideNormals[];

extern PlayerGold player[];

extern "C" {
char *strcpy(char *dst, const char *src);
char *strrchr(const char *s, int c);
__SIZE_TYPE__ strlen(const char *s);
int strcmp(const char *a, const char *b);
int atoi(const char *s);
}

void gameNetKick(int a);

extern "C" void *memset(void *dst, int c, __SIZE_TYPE__ n);

extern "C" int sprintf(char *dst, const char *fmt, ...);
extern int drawFrameNm;
extern int cacheLoadValid;
extern int cacheLoadDelayTime;
extern char cacheLoadName[];
int cdIsBusy(void);
void cdLoadAsync(char *name, void *dest, char *result, int size, int offset);

extern char *racePrefix[10];
extern "C" char *strstr(const char *s, const char *sub);

extern int gamePlayersPresent;
extern char interfaceOn;

extern int localPlayersAlive[4];
extern int localNmPlayersAlive;
extern int actionButton[4];
extern pad netLocalPad[4];
extern int gameControlPaused;
extern char hudNetWaiting;
extern char recallOn;
int gameIsPaused(void);
int DLG_Active(void);
int engineTaskActive(char *name);
int netGetCameraCustomControl(int player);
void msgHudRecall(char c);

extern int healthPotionsLeft[4];    // in this order: the other way round playerGetPotionsLeft depends on the layout
extern int manaPotionsLeft[4];

extern char netPrediction;
extern char thereIsACutPlayer;
void enumerateAlivePlayers(void);

int playerGetSkillRank(int p, int id);

extern int fadeTimer[][7];           // per player: the countdowns and heights of the fading HUD icons
extern int fadeIconY[][7];
extern int abilityTable[5][4];          // per class: the starting attributes
void playerRecomputeWeight(int p);
void setupDefaultEquipment(int p);

extern int spellButton1[4];
extern int spellButtonUp[4];
extern int spellButtonDown[4];

void equipItem(int slot, item::description *d, int a);

#include "vec.h"
extern int gameMultiPlayerMarkersOn;
extern _texture *haloTexture5;

// Draft, 136/178 aligned, same size: retail keeps the outgoing Point3 at sp+0 and `off` at sp+0x10 (ours the other way round)
// and numbers the colour/alpha/texture registers differently. `pos + off` (vec.h) is what puts `off` in memory.
// In a multi-player game, a ring of 45 sprites around the player's feet in the player's marker colour (white-flashing when the
// health is low), pulsing in size and opacity.
static inline void vecAdd(Point3 *r, const Point3 *a, const Point3 *b) { r->x = a->x + b->x; r->y = a->y + b->y; r->z = a->z + b->z; }

extern int nmPlayersAlive;
extern int playersAlive[];              // the numbers of the players that are alive

struct LightColor {
    int r, g, b, a;
};
extern LightColor haloColor[];          // per player: the colours of the recall effect's halo and light
extern LightColor castLightColor[];
extern char levelName[];
extern "C" int strcmp(const char *a, const char *b);
extern "C" char *strcpy(char *dst, const char *src);
extern char cutMode;
extern signed char playerRecalled;
extern signed char recallEnter;
extern Point3 recallPos[];              // where each player stood when the recall began
extern void gameGetFullLevelName(char *name);

// playerLogInventory moved to isolated.cpp (layout dependent).

// playerAmmoRemaining (the first ammunition item of the first page) is in isolated.cpp: layout dependent.

#include "gameobject.h"

void matMakeTransYaw(Matrix34 *m, Point3 at, short yaw);
void matRot(Matrix34 *m, int axis, short angle);
struct fxWeaponState;
void fxRunWeapon(item::description *d, _modelHeader *m, fxWeaponState *st, Point3 at, short heading, _modelHeader *m2,
                 AnimationState *a, float f0, int i0, int i1, float f1, Matrix34 *mat);

// From here on the global `pad` array hides the type name `pad`.
extern struct pad pad[4];

extern int cheatMode;

extern SkillTree::Node WarriorSkillTree[];      // each class's feats as the game ships them, ended by the name "END"
extern SkillTree::Node ClericSkillTree[];
extern SkillTree::Node ShadowKnightSkillTree[];
extern SkillTree::Node WizardSkillTree[];
extern SkillTree::Node RangerSkillTree[];

// (declared here, not in creature.h: one more prototype there changed how compareStatePackets compiles)
void modelGetCharAttachmentPos(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Point3 *pos,
                               Point3 *dir, float scale);

inline Point3 pointAdd(Point3 *a, Point3 *b) { return Point3(a->x + b->x, a->y + b->y, a->z + b->z); }
inline Point3 pointScale(Point3 *a, float s) { return Point3(a->x * s, a->y * s, a->z * s); }

// Player::castNewStyle is in playercast.cpp: here its code changed with the text before it and with new names in the
// shared headers.

extern char recallOn;
extern char interfaceOn;
extern int gameControlPaused;
void soundPlaySequence(AnimationHeader *h, Point3 at, float volume);

inline float dotXY(Point3 *a, Point3 *b) { return a->x * b->x + a->y * b->y; }

extern ParticleDef playerSlamParticle asm("slamParticle_007CB6E0");     // static in the unit; its initialiser is not decompiled yet

// Player::playerDrawWeaponEffects is in isolated.cpp: layout dependent.

#include "particle.h"
#include "insphere.h"

extern ParticleDef trailParticleSpark asm("trailParticleSpark_007CB550");   // static in the unit; initialiser not decompiled
extern ParticleDef blueSpark;
extern ParticleDef redSpark;
void modelGetCharAttachmentPos(_modelHeader *m, Point3 at, short heading, AnimationState *a, int index, Point3 *out,
                               Point3 *out2, float scale);

// The functions of this unit, in the original's order below.
void playerDeallocateArmorCaches(void);
void playerRaisePlayer(int p, Point3 at);
void playerCheckRecallHotKey(void);
int playerGetPotionsLeft(int p, int mana);
void resetPlayerAnimations(int p);
int playerGetFeatRank(int p, long long featId);
int playerNetDead(void);
void playerRecallSpell(void);
int recomputePaperDollModifiers(int p);
void playerRecomputeAbilityModifiers(void);
void cacheEquipment(char *name, ArmorCache *c, _modelHeader **model, _texture **tex);
float playerGetSlamDamageAdd(int level);

// Asks for the piece `d` of the armour in `cache` (its picture name, without the extension, names it).
static inline void loadPiece(ArmorCache *cache, char (*names)[0x80], int k, PlayerGold *g, item::description *d,
                             _modelHeader **model, _texture **tex)
{
    if (gamePlayersPresent && d->entry->texture) {
        char *name = names[k];
        item::getPicName(name, g->texIndex, d);
        name[strlen(name) - 4] = 0;
        cacheEquipment(name, cache, model, tex);
    }
}

// Copies the fields after the name of a feat node.
inline void copyProps(SkillTree::Node::Props *to, SkillTree::Node::Props *from)
{
    to->f20 = from->f20;
    to->f21 = from->f21;
    to->level = from->level;
    to->featId = from->featId;
    to->f24 = from->f24;
}

int Player::getSkillRank(int skill)
{
    return playerGetSkillRank(slot, skill);
}

// Spends `cost` of the player's energy; when there is not enough, the special attack in progress is cancelled and the
// "not enough" sound plays. Returns whether it was paid.
int Player::consumeEnergy(float cost)
{
    PlayerGold::Energy *e = &player[slot].energy;
    if (cost <= e->current) {
        e->current -= cost;
        return 1;
    }
    castStage = 0;
    if (action == PLAYER_SPECIAL_ATTACK)
        action = PLAYER_IDLE;
    playerPlaySound(slot, 4);
    return 0;
}

// Whether `p` is outside the view frustum (behind one of its four planes).
int Player::outsideFrustum(Point3 *p)
{
    gameBuildCollisionPlanes(p);
    for (int i = 0; i < 4; i++) {
        if (distanceToPlane(&gameFlatCollidePoints[i], &gameFlatCollideNormals[i], p) < 0.0f)
            return 1;
    }
    return 0;
}

// While charging (state 9) the player runs into things with its charge spell: the enemy in front of it at about the same height
// is hit, anything else only ends the charge.
void Player::msg_collision(GameObject *other)
{
    if (flags & 0x20000)
        return;
    if (action != PLAYER_CHARGING)
        return;
    SpellCharge *charge = (SpellCharge *)checkIfSpellIsRunning(typeid(SpellCharge));
    if ((other->flags & 0x1000220) == 0x20 && fabsf(other->pos.z - pos.z) < 60.0f) {
        charge->hitSomething(other);
        return;
    }
    charge->hitSomething(0);
}

// Gets the player off a mount: the last animation slot is reset and the state returns to 2.
void Player::dismount()
{
    animation.slots[animation.count - 1].weightOut = 1.0f;
    action = PLAYER_IDLE;
    actionFrame = frameNm;
    animation.slots[animation.count - 1].weightOutStep = (-0.08333333f);
}

// Whether the player may attack `other`: a creature that is not charmed, not an ally or a player-side object and not
// invulnerable (flags 8, 0x40, 0x1000000, flags64 0x4000000), unless the creature is marked friendly (flags64 0x800).
int Player::isEnemy(GameObject *other)
{
    int f = other->flags;
    Creature *c = (Creature *)other;
    if (!(f & 0x20))
        return 0;
    if (f & 8)
        return 0;
    if (f & 0x40)
        return 0;
    if (f & 0x1000000)
        return 0;
    if (c->charmTimer)
        return 0;
    long long state = c->flags64;
    if (state & 0x4000000)
        return 0;
    if (state & 0x800)
        return 0;
    return 1;
}

// Takes the player's object out of the player table (unless the net prediction owns it) and refreshes the alive list.
Player::~Player()
{
    if (!netPrediction) {
        if (!cutPlayer)
            player[slot].creature = 0;
        else
            thereIsACutPlayer = 0;
        for (int i = 0; i < 5; i++)
            player[slot].f5574[i] = 0;
    }
    enumerateAlivePlayers();
}

// Finds an entry of the equipment (or weapon) tables from a name like "helmet12": the name without its extension and trailing
// number picks the group, the number the entry of it. Returns 0 when there is none.
EqEntry *eqFind(char *name, int weapon)
{
    char buf[80];
    int nmGroups;
    EqGroup *groups;
    if (weapon) {
        nmGroups = nmWGroups;
        groups = wGroup;
    } else {
        nmGroups = nmEqGroups;
        groups = eqGroup;
    }
    strcpy(buf, name);
    if (strrchr(buf, '.'))
        *strrchr(buf, '.') = 0;
    if (!buf[0])
        return 0;
    char *p = buf + strlen(buf) - 1;
    while (p > buf && *p >= '0' && *p <= '9')
        p--;
    p++;
    int num = atoi(p);
    if (!*p)
        num = -1;
    *p = 0;
    for (int i = 0; i < nmGroups; i++) {
        if (!strcmp(buf, groups[i].name)) {
            for (int j = 0; j < groups[i].count; j++) {
                if (groups[i].entries[j].id == num)
                    return &groups[i].entries[j];
            }
        }
    }
    return 0;
}

// Loads the headers of the equipment and weapon caches from the disc and turns their offsets into pointers.
void playerInitArmorCache(void)
{
    int size;
    int small = nmPlayers >= 2 || coreForceSmallCharacters;
    char *name = (char *)(small ? "eqcache2.hdr" : "eqcache.hdr");
    cdDirectoryLookup(name, 0, &size, 0);
    size = (size + 0x7FF) & ~0x7FF;
    eqLumpHeader = (char *)memAlloc(size, "eqCache header");
    cdLoad(name, eqLumpHeader, size, 0);
    nmEqGroups = *(int *)eqLumpHeader;
    eqGroup = (EqGroup *)(eqLumpHeader + 4);
    for (int i = 0; i < nmEqGroups; i++) {
#ifdef FAYDARK_PC
        FILE_RELOCATE(eqGroup[i].name, eqLumpHeader);
        FILE_RELOCATE(eqGroup[i].entries, eqLumpHeader);
#else
        eqGroup[i].name += (ptrint)eqLumpHeader;
        eqGroup[i].entries = (EqEntry *)((char *)eqGroup[i].entries + (ptrint)eqLumpHeader);
#endif
    }
    char *wname = "wcache.hdr";
    cdDirectoryLookup(wname, 0, &size, 0);
    size = (size + 0x7FF) & ~0x7FF;
    wLumpHeader = (char *)memAlloc(size, "wCache header");
    cdLoad(wname, wLumpHeader, size, 0);
    nmWGroups = *(int *)wLumpHeader;
    wGroup = (EqGroup *)(wLumpHeader + 4);
    for (int i = 0; i < nmWGroups; i++) {
#ifdef FAYDARK_PC
        FILE_RELOCATE(wGroup[i].name, wLumpHeader);
        FILE_RELOCATE(wGroup[i].entries, wLumpHeader);
#else
        wGroup[i].name += (ptrint)wLumpHeader;
        wGroup[i].entries = (EqEntry *)((char *)wGroup[i].entries + (ptrint)wLumpHeader);
#endif
    }
    for (int p = 0; p < 4; p++) {
        cache_007CB770[6][p].isWeapon = 1;
        cache_007CB770[5][p].isWeapon = 1;
        cache_007CB770[9][p].isWeapon = 1;
        cache_007CB770[7][p].isWeapon = 1;
        cache_007CB770[8][p].isWeapon = 1;
    }
}

// Whether every player's cached armour was built for the player's texture set and for the current character size.
int playerCheckArmorCacheRaces(void)
{
    for (int i = 0; i < nmPlayers; i++) {
        if (cache_007CB770[0][i].texIndex != player[i].texIndex + 1)
            return 0;
        if (cache_007CB770[0][i].small != (nmPlayers >= 2 || coreForceSmallCharacters))
            return 0;
    }
    return 1;
}

// Gives the model and texture of the piece of equipment `name` if the cache `c` holds it; otherwise asks for it to be loaded
// from the cache file (one cache at a time, a few frames apart) and returns nothing until it has arrived. Last in the file:
// playerEvadeHandler and playerNewQuickSpellToggle are matched by luck and change when this is compiled before them
// (tools/fragile.py).
void cacheEquipment(char *name, ArmorCache *c, _modelHeader **model, _texture **tex)
{
    if (c->loaded && !strcmp(name, c->name)) {
        *tex = (_texture *)c->mem;
        *model = (_modelHeader *)((char *)c->mem + c->modelOffset);
        return;
    }
    *model = 0;
    *tex = 0;
    ArmorCache *loading = cacheLoadCache;
    if (!loading) {
        char buf[64];
        if (c->retryDelay) {
            c->retryDelay--;
            return;
        }
        sprintf(buf, "%s", name);
        if (eqFind(buf, c->isWeapon)) {
            cacheLoadValid = c->loaded;
            cacheLoadDelayTime = drawFrameNm;
            cacheLoadCache = c;
            strcpy(cacheLoadName, name);
            c->loaded = 0;
            c->loading = 0;
        } else
            c->retryDelay = 600;
    } else {
        if (drawFrameNm - cacheLoadDelayTime < 4)
            return;
        if (!loading->loading) {
            if (cdIsBusy())
                return;
            if (cacheLoadValid)
                textureFreeTexture((_texture *)loading->mem);
            loading->loading = 1;
            EqEntry *e = eqFind(cacheLoadName, loading->isWeapon);
            int start = e[0].offset << 11;
            int modelOffset = (e[1].offset << 11) - start;
            int size = modelOffset + (e[1].size << 11);
            if (loading->isWeapon) {
                cdLoadAsync("wcache.dat", loading->mem, &cacheCdDone, size, e[0].offset << 11);
            } else {
                cdLoadAsync((char *)(loading->small ? "eqcache2.dat" : "eqcache.dat"), loading->mem, &cacheCdDone, size, start);
            }
            loading->modelOffset = modelOffset;
        } else {
            if (!cacheCdDone)
                return;
            textureInitTexture((_texture *)loading->mem);
            modelInitModel((char *)loading->mem + loading->modelOffset);
            strcpy(loading->name, cacheLoadName);
            loading->loaded = 1;
            cacheLoadCache = 0;
        }
    }
}

// Frees the armour caches of the four players, waiting for a load that is still running, and the equipment headers.
void playerDeallocateArmorCaches(void)
{
    if (cacheLoadCache) {
        while (!cacheCdDone)
            cdWait();
        cacheLoadCache = 0;
    }
    for (int p = 0; p < 4; p++) {
        for (int s = 0; s < 10; s++) {
            ArmorCache *c = &cache_007CB770[s][p];
            if (c->mem) {
                memFree(c->mem);
                c->mem = 0;
                c->loaded = 0;
            }
            memset(c, 0, sizeof(ArmorCache));
        }
    }
    if (eqLumpHeader) {
        memFree(eqLumpHeader);
        eqLumpHeader = 0;
    }
    if (wLumpHeader) {
        memFree(wLumpHeader);
        wLumpHeader = 0;
    }
}

// Draft, 404 of 409: experience is cleared before hpv.healthPool (0x1a1980).
// The state of a new character in slot p: everything cleared, the starting values of its class (hit points and energy by
// class, 10 energy, 500 gold, 125 weight capacity), the attributes from `stats` or from the class table.
void playerInit(int p, int race, char *name, signed char look0, signed char look1, signed char look2, signed char look3,
                char *stats)
{
    memset(&player[p], 0, sizeof(PlayerGold));
    player[p].f0A8 = player[p].f0E7 = player[p].blank.f5DAE = 0xAA;
    for (int i = 0; i < 64; i++) {
        player[p].skills[i].id = -1;
        player[p].skills[i].rank = -1;
    }
    player[p].texIndex = race;
    if ((unsigned)race < 2)
        player[p].charClass = 0;
    else if (race == 8 || race == 9)
        player[p].charClass = 2;
    else if (race == 4 || race == 5)
        player[p].charClass = 1;
    else if (race == 2 || race == 3)
        player[p].charClass = 3;
    else if (race == 6 || race == 7)
        player[p].charClass = 4;
    else
        player[p].charClass = 3;
    for (int i = 0; i < 7; i++) {
        fadeTimer[p][i] = 0;
        fadeIconY[p][i] = 0;
    }
    for (int i = 0; i < 64; i++)
        for (int page = 2; page >= 0; page--)
            player[p].pages[page].slots[i].entry = 0;
    player[p].pages[0].used = 0;
    player[p].pages[1].used = 0;
    player[p].pages[2].used = 0;
    strcpy(player[p].savedLevel, "None");
    player[p].energy.pool = 0;
    player[p].energy.current = 10.0f;
    player[p].energy.max = 10.0f;
    player[p].gold = 500;
    player[p].healthPoolStep = 0.075f;
    player[p].energyPoolStep = 0.075f;
    player[p].carry.maxWeight = 125.0f;
    player[p].carry.weight = 0;
    player[p].abilityPoints = 0;
    player[p].statsPlayer = 0;
    player[p].pointsSpent = 1;
    for (int i = 63; i >= 0; i--)
        player[p].featRank[i] = 0;
    player[p].f0E4 = 0;
    player[p].f0E5 = 0;
    player[p].f0E6 = 0;
    player[p].stunResistance = 0;
    player[p].damageMax = 2;
    player[p].damageMin = 1;
    player[p].f0DC = 1;
    player[p].attack = 11;
    player[p].experience = 0;
    player[p].hpv.healthPool = 0;
    player[p].takenLevel = 1;
    player[p].level = 1;
    player[p].f4560 = 0;
    player[p].creature = 0;
    player[p].f556C = -1;
    player[p].questCount = 0;
    player[p].animSet = 5;
    for (int i = 15; i >= 0; i--)
        player[p].equipped[i] = 0;
    player[p].figureYaw = 0;
    player[p].f5C16 = 0;
    player[p].blockTime = 0;
    player[p].spellButtons = 0;
    player[p].weaponSet = 0;
    player[p].quickSpell[0] = 0;
    player[p].quickSpell[1] = 1;
    player[p].quickSpellShown = 0;
    player[p].quickSpellFade = 0;
    for (int i = 1; i >= 0; i--)
        player[p].weaponSets[i] = 0;
    for (int i = 0; i < 15; i++) {
        player[p].skillSlots[i].active = 0;
        player[p].skillSlots[i].skill = -1;
    }
    player[p].f5C04 = 0;
    player[p].hp = player[p].hpv.maxHp;
    player[p].quickSpellStep = 0;
    player[p].f5C00 = 0;
    player[p].quickSpellScroll = 0;
    player[p].energy.current = player[p].energy.max;
    player[p].carry.weight = 0;
    if (stats) {
        player[p].baseAttr[0] = stats[0];
        player[p].baseAttr[1] = stats[1];
        player[p].baseAttr[2] = stats[2];
        player[p].baseAttr[3] = stats[3];
    } else {
        player[p].baseAttr[0] = abilityTable[player[p].charClass][0];
        player[p].baseAttr[1] = abilityTable[player[p].charClass][1];
        player[p].baseAttr[2] = abilityTable[player[p].charClass][2];
        player[p].baseAttr[3] = abilityTable[player[p].charClass][3];
    }
    playerRecomputeWeight(p);
    strcpy(player[p].name, name);
    player[p].look0 = look0;
    player[p].look1 = look1;
    player[p].look2 = look2;
    player[p].look3 = look3;
    if (player[p].charClass == 0) {
        player[p].hp = 53.0f;
        player[p].energy.current = 16.0f;
    } else if (player[p].charClass == 2) {
        player[p].hp = 53.0f;
        player[p].energy.current = 25.0f;
    } else if (player[p].charClass == 1) {
        player[p].hp = 53.0f;
        player[p].energy.current = 35.0f;
    } else if (player[p].charClass == 3) {
        player[p].hp = 53.0f;
        player[p].energy.current = 21.0f;
    } else if (player[p].charClass == 4) {
        player[p].hp = 53.0f;
        player[p].energy.current = 40.0f;
    }
    playerRecomputeAbilityModifiers();
    setupDefaultEquipment(p);
}

// The player's body, and what slot `i` of its animation plays: an AnimationHeader (animationstate.h has the field as AnimData).
#define BODY ((Player *)g->creature)
#define SLOT_ANIM(i) (*(AnimationHeader **)&BODY->animation.slots[i].anim)

// Puts the first four animation slots of a living player back to its idle set (weapon style `animSet`) and clears the rest.
void resetPlayerAnimations(int p)
{
    PlayerGold *g = &player[p];
    if (!g->creature)
        return;
    if (g->hp <= 0)
        return;
    int base = g->animSet * 13;
    BODY->animation.slots[0].weightIn = 1.0f;
    BODY->animation.slots[0].weightOut = 1.0f;
    BODY->animation.slots[0].flags = 0x1205;
    if (BODY->cutPlayer) {
        if (player[p].animSet == 1)
            SLOT_ANIM(0) = (AnimationHeader *)lumpFindResource((char *)player[p].creature->resources->id, "dhs_idled.anm");
        else if (player[p].animSet == 2)
            SLOT_ANIM(0) = (AnimationHeader *)lumpFindResource((char *)player[p].creature->resources->id, "dha_idled.anm");
        else if (player[p].animSet == 3)
            SLOT_ANIM(0) = (AnimationHeader *)lumpFindResource((char *)player[p].creature->resources->id, "l_idled.anm");
        else if (player[p].animSet == 4)
            SLOT_ANIM(0) = (AnimationHeader *)lumpFindResource((char *)player[p].creature->resources->id, "b_idled.anm");
        else if (player[p].animSet == 7)
            SLOT_ANIM(0) = (AnimationHeader *)lumpFindResource((char *)player[p].creature->resources->id, "dw_idled.anm");
        else
            SLOT_ANIM(0) = (AnimationHeader *)lumpFindResource((char *)player[p].creature->resources->id, "ohw_idled.anm");
    } else
        SLOT_ANIM(0) = (AnimationHeader *)BODY->resources[base + 8].anim;
    SLOT_ANIM(1) = (AnimationHeader *)BODY->resources[base + 9].anim;
    BODY->animation.slots[1].weightIn = 0;
    BODY->animation.slots[1].weightOut = 0;
    BODY->animation.slots[1].flags = 0x1205;
    SLOT_ANIM(2) = (AnimationHeader *)BODY->resources[base + 10].anim;
    BODY->animation.slots[2].weightIn = 0;
    BODY->animation.slots[2].weightOut = 0;
    BODY->animation.slots[2].flags = 0x1205;
    SLOT_ANIM(3) = (AnimationHeader *)BODY->resources[base + 11].anim;
    BODY->animation.slots[3].weightIn = 0;
    BODY->animation.slots[3].weightOut = 0;
    BODY->animation.slots[3].flags = 0x1205;
    BODY->animation.slots[4].weightIn = 0;
    BODY->animation.slots[4].weightOut = 0;
    animResetFramestates(&BODY->animation);
}

// Draft, 502/513 aligned (0x804 vs 0x7dc). What made the difference: the early return stores damageTaken first (retail then
// jumps past the final `hurtFlags = 0`), and `at` is written through a pointer (retail keeps &at in s1). What is left: the
// first `player[slot].hp -= damage` has the multiplication as `mult a3,v0` + `mflo v0` where retail has the 3-operand
// `mult v0,a3,v0` (one instruction fewer, here and in the later accesses).
// What the player does with the damage it received this frame (kinds in hurtFlags): knockback and the hurt or knockdown
// animation, the health lost with blood and gut chunks, the death (disintegration, falling animation, the other player's
// "ouch"), and the chance of a flinch.
extern int cheatInvulnerability;
extern int g_BloodLevel;
extern char netForceLocalUpdate;
extern "C" int sprintf(char *dst, const char *fmt, ...);
void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);
void disintegrationEffect(GameObject *o, _modelHeader *m, AnimationState *a, Point3 at, short heading, float s, float t,
                          int flag);
void enumerateAlivePlayers(void);

// Eases the last playing animation out: it fades over `t`, and its weight is not above 1.
static inline void easeLastAnimation(Player *p, float t)
{
    if (p->animation.count >= 5) {
        p->animation.slots[p->animation.count - 1].weightOutStep = t;
        if (p->animation.slots[p->animation.count - 1].weightOut > 1.0f)
            p->animation.slots[p->animation.count - 1].weightOut = 1.0f;
    }
}

void Player::playerDamageHandler()
{
    if (!(hurtFlags & 0x20000000)) {
        if (cutMode || DLG_Active()) {
            damageTaken = 0;
            hurtFlags = 0;
            return;
        }
    }
    int hits = 0;
    if (hurtFlags & 0x3C0000) {
        if (hurtFlags & 0x40000) {
            slideSpeed = 100.0f;
            hits = 1;
        } else if (hurtFlags & 0x80000) {
            slideSpeed = 150.0f;
            hits = 2;
        } else if (hurtFlags & 0x100000) {
            slideSpeed = 200.0f;
            hits = 3;
        } else if (hurtFlags & 0x200000) {
            slideSpeed = 250.0f;
            hits = 3;
        }
    }
    if (hits > 0) {
        short dir = hurtDir - heading;
        if (action == PLAYER_BLOCKING) {
            if (dir < -0x5FFF || dir >= 0x6000)
                hits = 1;
        }
        action = PLAYER_STUNNED;
        actionFrame = frameNm;
        if (netPlayerIsLocal(slot))
            netForceLocalUpdate = 1;
        playerPlaySound(slot, 12);
        if (hits >= 2) {
            char name[0x40];
            if ((unsigned char)(player[slot].animSet - 2) < 2)
                sprintf(name, "knockdown2_");
            else
                sprintf(name, "knockdown1_");
            if (dir < -0x5FFF || dir >= 0x6000)
                strcat(name, "a.anm");
            else if ((unsigned short)(dir + 0x6000) < 0x4001)
                strcat(name, "c.anm");
            else if ((unsigned short)(dir + 0x2000) < 0x4001)
                strcat(name, "b.anm");
            else
                strcat(name, "d.anm");
            if (!playerIsAnimPlaying(name)) {
                easeLastAnimation(this, -0.08333333f);
                animAddOneShot(&animation, (AnimationHeader *)lumpFindResource((char *)resources->id, name), 0.1f,
                        0.1f, 0x80A);
            }
        } else {
            easeLastAnimation(this, -0.08333333f);
            animAddOneShot(&animation,
                    (AnimationHeader *)resources[8 + 13 * player[slot].animSet + 7].anim, 0.1f, 0.1f, 10);
        }
    }
    float damage = damageTaken;
    if (damage > 0 && action != PLAYER_DEAD) {
        if (cheatInvulnerability && !(hurtFlags & 0x20000000)) {
            damageTaken = 0;
            damage = 0;
        }
        player[slot].hp -= damage;
        Point3 at(pos.x, pos.y, pos.z + 36.0f);
        if (g_BloodLevel > 0 || netNetworkMode) {
            if (hurtFlags & 0xD) {
                if (g_BloodLevel > 0)
                    addEffect(0, at);
                if (!(syncRand() & 7)) {
                    void *mem = blockAlloc(sizeof(GutChunk));
                    if (mem)
                        new (mem) GutChunk(at, 2, 1, 1.0f);
                }
            }
        }
        if (hurtFlags & 0x10) {
            if (player[slot].hp <= 0)
                disintegrationEffect(this, modelHeader, &animation, pos, heading, 1.0f, 0.0f, 0);
        }
        damageTaken = 0;
        flags |= 0x100;
        if (player[slot].hp <= damageTaken) {
            flags |= 0x8;
            player[slot].hp = damageTaken;
            int race = player[slot].texIndex;
            if (((unsigned)race < 2 || race == 4 || race == 5 || race == 8 || race == 9) && player[slot].animSet == 2)
                animAddTransitionTo(&animation, (AnimationHeader *)resources[2].anim, 0.5f, 0x206);
            else
                animAddTransitionTo(&animation, (AnimationHeader *)resources[1].anim, 0.5f, 0x206);
            action = PLAYER_DEAD;
            actionFrame = frameNm;
            flags |= 1;
            enumerateAlivePlayers();
            if (netPlayerIsLocal(slot)) {
                gameNetKick(1);
                netForceLocalUpdate = 1;
            }
            if (nmPlayers >= 2) {
                int other = slot == 0;
                if (player[other].hp > 0)
                    playerPlaySound(other, 3);
            }
        } else if (!(hurtFlags & 0x400000)) {
            if (action != PLAYER_STUNNED && action != 7 && attackMode != 2) {
                float chance = 0.04f - player[slot].stunResistance * 0.04f;
                if (chance < damageTaken)
                    chance = damageTaken;
                if ((float)syncRand() < chance * 65536.0f || (hurtFlags & 0x4000000)) {
                    action = PLAYER_STUNNED;
                    actionFrame = frameNm;
                    if (netPlayerIsLocal(slot))
                        netForceLocalUpdate = 1;
                    playerPlaySound(slot, 12);
                    easeLastAnimation(this, -0.08333333f);
                    animAddOneShot(&animation,
                            (AnimationHeader *)resources[8 + 13 * player[slot].animSet + 7].anim, 0.1f,
                            0.1f, 10);
                }
            }
        }
    }
    hurtFlags = 0;
}

// The energy the player regenerates in a frame: a share of the maximum energy that the energy feat (0x200), the gear bonus,
// the equipped items' attribute 12, the Blessed spell and the regeneration skill raise; then the pool of energy left is paid out.
void Player::playerRegenerateEnergy()
{
    if (flags & 0x20000)
        return;
    PlayerGold *g = &player[slot];
    if (g->hp <= 0)
        return;
    if (g->energy.current < g->energy.max) {
        float rate = g->energy.max * 0.0001f;
        float rank = playerGetFeatRank(slot, 0x200);
        if (rank > 0)
            rate *= rank * 0.15f + 1.2f;
        rate += abilityBonus[1] * 0.0001f;
        if (g->charClass == 0)
            rate = 0;
        for (int i = 0; i < 16; i++) {
            item::description *d = g->equipped[i];
            if (!d || !d->entry)
                continue;
            rate *= getAttribute(d, 12) * 0.01f + 1.0f;
        }
        SpellBlessed *blessed = (SpellBlessed *)checkIfSpellIsRunning(typeid(SpellBlessed));
        if (blessed)
            rate += rate * (blessed->getRegenAmount() * 0.01f);
        int regen = playerGetSkillRank(slot, 0x13);
        if (regen)
            rate += rate * (((SkillRegeneration *)skills[19])->getRegenAmount(regen) * 0.01f);
        g->energy.current += rate;
        if (g->energy.current > g->energy.max)
            g->energy.current = g->energy.max;
    }
    if (g->energy.pool > 0) {
        g->energy.current += g->energyPoolStep;
        if (g->energy.current > g->energy.max) {
            g->energy.current = g->energy.max;
            g->energy.pool = 0;
        }
        g->energy.pool -= g->energyPoolStep;
        if (g->energy.pool < 0)
            g->energy.pool = 0;
    }
}

// The health the player regenerates in a frame: a share of the maximum health that the regeneration feat (0x10), the gear
// bonus and the equipped items' attribute 11 raise; then the pool of health a potion left is paid out.
void Player::playerRegenerateHealth()
{
    if (flags & 0x20000)
        return;
    PlayerGold *g = &player[slot];
    if (g->hp <= 0)
        return;
    if (g->hp < g->hpv.maxHp) {
        float rate = g->hpv.maxHp * 0.0001f;
        float rank = playerGetFeatRank(slot, 0x10);
        if (rank > 0)
            rate *= rank * 0.1f + 1.2f;
        rate += abilityBonus[3] * 0.0001f;
        for (int i = 0; i < 16; i++) {
            item::description *d = g->equipped[i];
            if (!d || !d->entry)
                continue;
            rate *= getAttribute(d, 11) * 0.01f + 1.0f;
        }
        g->hp += rate;
        if (g->hp > g->hpv.maxHp)
            g->hp = g->hpv.maxHp;
    }
    if (g->hpv.healthPool > 0) {
        g->hp += g->healthPoolStep;
        if (g->hp > g->hpv.maxHp) {
            g->hp = g->hpv.maxHp;
            g->hpv.healthPool = 0;
        }
        g->hpv.healthPool -= g->healthPoolStep;
        if (g->hpv.healthPool < 0)
            g->hpv.healthPool = 0;
    }
}

// Slides the player's velocity (scaled by D_004803D0 for the test, 60 for the result) along the view frustum: when the player
// is outside it, each plane it is behind goes into *planeMask and a velocity heading into the plane loses that part; a second
// such plane stops it. Returns 1 when *vel was replaced by the clipped velocity.
int Player::clipVelocityToFrustum(Point3 *vel, int *planeMask)
{
    Point3 v;
    int clipped = 0;
    *planeMask = 0;
    v = Point3(vel->x * 0.016666666f, vel->y * 0.016666666f, vel->z * 0.016666666f);
    if (outsideFrustum(&pos)) {
        for (int i = 0; i < 4; i++) {
            if (distanceToPlane(&gameFlatCollidePoints[i], &gameFlatCollideNormals[i], &pos) < 0.0f) {
                float d = dot(v, gameFlatCollideNormals[i]);
                *planeMask |= 1 << i;
                if (d < 0.0f) {
                    if (clipped) {
                        v.x = 0.0f;
                        v.y = 0.0f;
                        v.z = 0.0f;
                        break;
                    }
                    clipped = 1;
                    v = v - gameFlatCollideNormals[i] * d;
                }
            }
        }
        if (clipped) {
            *vel = Point3(v.x * 60.0f, v.y * 60.0f, v.z * 60.0f);
            return 1;
        }
    }
    return 0;
}

// Adds up what the worn items give player `p`: the armour total (returned, with half of attribute 2) and, written into the
// creature, the five resistances (attributes 0-4) and into the player's maximum health and energy (attributes 5 and 6).
// The off-hand slot (3) is skipped while the active weapon set holds a bow.
int recomputePaperDollModifiers(int p)
{
    PlayerGold *g = &player[p];
    if (!g->creature)
        return 0;
    int armor = 0;
    for (int i = 4; i >= 0; i--)
        g->creature->resist[i] = 0.0f;
    item::description *held = g->weaponSets[g->weaponSet];
    for (int slot = 0; slot < 16; slot++) {
        if (held && slot == 3 && held->entry->weaponKind == 4)
            continue;
        item::description *d = g->equipped[slot];
        if (!d)
            continue;
        if (d->entry->category == 1)
            armor += item::getArmorBonus(d);
        for (int k = 0; k < 5; k++)
            g->creature->resist[k] += getAttribute(d, k) * 0.01f;
        if (g->equipped[slot]->entry->category != 1)
            armor += getAttribute(d, 13);
        g->hpv.maxHp += getAttribute(d, 5);
        g->energy.max += getAttribute(d, 6);
    }
    return armor + g->attr[2] / 2;
}

// Changes the player's state: 0 goes to the idle animation, 1 to the ready stance (speed 80).
void Player::setState(int state)
{
    int base = player[slot].animSet * 13;
    switch (state) {
    case 0:
        if (levelFlags & 0x10000000) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[4].anim, 0.3f, 3);
        } else {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[base + 8].anim, 0.3f, 3);
        }
        action = PLAYER_SHOOTING;
        break;
    case 1:
        moveSpeed = 80.0f;
        resetRouting();
        if (action != state)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[base + 9].anim, 0.1f, 3);
        animGlobalSync(&animation);
        action = (PlayerState)state;
        break;
    }
}

// Runs the recall spell: the lights of the effect are set when it starts (60 frames), and when it ends the players go
// back to the hub of the area they are in (or to the level they were saved in, if they are in a hub already).
void playerRecallSpell(void)
{
    if (!recallOn)
        return;
    if (recallOn == 60) {
        for (int i = 0; i < nmPlayers; i++) {
            haloColor[i].r = 100;
            haloColor[i].g = 200;
            haloColor[i].b = 255;
            castLightColor[i].r = 0x56;
            castLightColor[i].g = 0x7E;
            castLightColor[i].b = 0xFA;
            castLightColor[i].a = -0x60;
            lightIntensity[i] = 0;
            lightInc[i] = 0.05f;
        }
    }
    recallOn--;
    if (recallOn)
        return;
    for (int i = 0; i < nmPlayers; i++) {
        lightIntensity[i] = 0;
        lightInc[i] = 0;
        Creature *c = player[i].creature;
        if (c)
            lightDeactivate(&((Player *)c)->light4F4);
    }
    if (cutMode || !nmPlayersAlive)
        return;
    char *level = levelName + 0x51;
    if (strcmp("kelethin", level) && strcmp("gnomehub", level) && strcmp("beachhub", level) &&
        strcmp("elfhub", level) && strcmp("airhub", level)) {
        for (int i = 0; i < nmPlayers; i++) {
            Creature *c = player[i].creature;
            if (c && player[i].hp > 0) {
                player[i].savedPos = c->pos;
            } else {
                player[i].savedPos = objectFindEmptySpot(player[playersAlive[0]].creature->pos, 0x48, 0x18, 0);
            }
            gameGetFullLevelName(player[i].savedLevel);
        }
        recallEnter = 1;
        if (levelFlags & 0x20000)
            memcpy(levelName, "kelethin", 9);
        else if (levelFlags & 0x10000)
            memcpy(levelName, "gnomehub", 9);
        else if (levelFlags & 0x8000)
            memcpy(levelName, "beachhub", 9);
        else if (levelFlags & 0x400)
            memcpy(levelName, "elfhub", 7);
        else if (levelFlags & 0x200)
            memcpy(levelName, "airhub", 7);
    } else {
        playerRecalled = 1;
        for (int i = 0; i < nmPlayers; i++)
            recallPos[i] = player[i].savedPos;
        strcpy(levelName, player[0].savedLevel);
    }
    levelName[0x50] = -3;
}

// Adds up the weight of everything player `p` carries; ammunition counts for half with the feat 0x10000.
void playerRecomputeWeight(int p)
{
    PlayerGold *g = &player[p];
    g->carry.weight = 0;
    for (int page = 0; page < 3; page++) {
        int *used = &g->pages[page].used;
        for (int i = 0; i < *used; i++) {
            item::description *d = (item::description *)&g->pages[page].slots[i];
            if (!d)
                continue;
            float scale = 1.0f;
            if (d->entry->armorKind == 8 && playerGetFeatRank(p, 0x10000))
                scale = 0.5f;
            g->carry.weight += item::getWeight(d) * scale;
        }
    }
}

// Exact with a guess: `health` in the choice of the class's energy is set and never used. Retail (0x1a5838-0x1a587c) keeps the 0 of `base` alive up to
// the last test and compares with 4 from a register, so the last branch held one more statement when the compiler made the conditional moves;
// which one, retail does not show. Accepted by the owner on 2026-12-30.
// Works out from the attributes (the character's own
// plus what the worn items give) what the creature gets: the bonus of each attribute, the maximum health, energy and weight,
// the armour (statE); the current health and energy are cut to the new maximum.
void playerRecomputeAbilityModifiers(void)
{
    for (int p = 0; p < nmPlayers; p++) {
        PlayerGold *g = &player[p];
        if (!g->creature)
            continue;
        for (int i = 0; i < 4; i++)
            g->attr[i] = g->baseAttr[i];
        g->stunResistance = 0.0f;
        for (int i = 0; i < 16; i++) {
            item::description *d = g->equipped[i];
            if (!d)
                continue;
            g->attr[0] += getAttribute(d, 7);
            g->attr[1] += getAttribute(d, 8);
            g->attr[2] += getAttribute(d, 9);
            g->attr[3] += getAttribute(d, 10);
            g->stunResistance += getAttribute(d, 0x1E) * 0.01f;
        }
        for (int k = 0; k < 4; k++) {
            int bonus = g->attr[k] - 5;
            ((Player *)g->creature)->abilityBonus[k] = bonus;
            if (k == 0 || k == 2)
            {
                bonus = g->attr[k] - 0x1E;
                ((Player *)g->creature)->abilityBonus[k] = bonus;
            }
#ifdef FAYDARK_PC
            if (host_balance && bonus > 127)            // a byte: in the original everything above this is lost
                ((Player *)g->creature)->abilityBonus[k] = 127;
#endif
            if (((Player *)g->creature)->abilityBonus[k] < 0)
                ((Player *)g->creature)->abilityBonus[k] = 0;
        }
        if (g->charClass == 0) {
            player[p].energy.perLevel = 0x12;
            player[p].energy.max = 4.0f;
        } else if (g->charClass == 2) {
            player[p].energy.perLevel = 0xE;
            player[p].energy.max = 5.0f;
        } else if (g->charClass == 1) {
            player[p].energy.perLevel = 0x10;
            player[p].energy.max = 7.0f;
        } else if (g->charClass == 4) {
            player[p].energy.perLevel = 0xC;
            player[p].energy.max = 10.0f;
        } else if (g->charClass == 3) {
            player[p].energy.perLevel = 0xE;
            player[p].energy.max = 6.0f;
        }
        g->hpv.maxHp = player[p].energy.perLevel * (player[p].level + 1);
        g->hpv.maxHp = g->hpv.maxHp + playerGetFeatRank(p, 0x80) * 3 + g->attr[3] / 2;
        // The class's energy and health for a level, as in the table above; the health is not used here.
        int base = 0;
        int health = 0;
        if (g->charClass == 0) {
            health = 18;
            base = 6;
        } else if (g->charClass == 2) {
            health = 14;
            base = 8;
        } else if (g->charClass == 1) {
            health = 16;
            base = 10;
        } else if (g->charClass == 4) {
            health = 12;
            base = 14;
        } else if (g->charClass == 3) {
            health = 14;
            base = 9;
        }
        player[p].energy.max = base * player[p].level;
        player[p].energy.max = player[p].energy.max + playerGetFeatRank(((Player *)g->creature)->slot, 0x100) * 5 + g->attr[1] / 2;
        player[p].carry.maxWeight = g->attr[0] + 0x7D;
        player[p].carry.maxWeight += playerGetFeatRank(((Player *)g->creature)->slot, 0x40) * 15.0f;
        if (cheatMode)
            player[p].carry.maxWeight += 5e+3f;
#ifdef FAYDARK_PC
        g->hpv.maxHp += attributeReward(g->charClass, 3, g->attr[3]);
        g->energy.max += attributeReward(g->charClass, 1, g->attr[1]);
#endif
        if (9999.0f < g->carry.maxWeight)
            g->carry.maxWeight = 9999.0f;
        if (g->creature)
            g->creature->statE = recomputePaperDollModifiers(p);
        if (player[p].energy.max < player[p].energy.current)
            player[p].energy.current = player[p].energy.max;
        if (g->hpv.maxHp < g->hp)
            g->hp = g->hpv.maxHp;
    }
}

// The rank player `p` has in the feat `featId` of its class's skill tree, 0 when it is unlearned or not in the tree.
int playerGetFeatRank(int p, long long featId)
{
    if ((unsigned)p >= 5)
        return 0;
    PlayerGold *g = &player[p];
    for (int i = 0; i < 64; i++) {
        if (gSkillTree[g->charClass].nodes[i].props.featId == featId) {
            if (g->featRank[i] < 0)
                return 0;
            return g->featRank[i];
        }
    }
    return 0;
}

// Raises the rank of the feat `featId` of player `p` to `rank` (it never lowers it).
void playerSetFeatRank(int p, long long featId, int rank)
{
    PlayerGold *g = &player[p];
    for (int i = 0; i < 64; i++) {
        if (gSkillTree[g->charClass].nodes[i].props.featId == featId) {
            if (g->featRank[i] < rank)
                g->featRank[i] = rank;
            return;
        }
    }
}

// Whether player `p` can block with `action` (11 never): not with a bow in the hand, and only while holding something.
int playerCanBlock(int p, int action)
{
    item::description *weapon = player[p].equipped[2];
    if (action == PLAYER_EVADING)
        return 0;
    if (weapon && weapon->entry->weaponKind == 4)
        return 0;
    if (player[p].equipped[2])
        return 1;
    if (player[p].equipped[0])
        return 1;
    return player[p].equipped[3] != 0;
}

// The sound of a step: the flags of the item in hand (the first equipped one) pick the sound; 0x80000 when there is none.
void Player::footFallSound()
{
    int flags = 0x80000;
    item::description *d = player[slot].equipped[4];
    if (d || (d = player[slot].equipped[10]))
        flags = d->flags;
    gameFootstepSound(pos, quiet, 0, flags);
}

// Draft, same size, 393/431 aligned. What is left is register allocation (the enemy and the kind swap s3/s4; the `bit`
// variable is a retail-like guess: written as `kind |= 0x80000;` etc. the registers match but it is 2 instructions longer),
// the `blocked` flag (retail has an extra `sltu` after the xori of typeid !=) and the retail frame layout of `range`
// (the lowest slot, hence declared first). Retail builds the ray from `pos + Point3(0, 0, 36)` and `enemy->pos - pos` as
// temporaries. Declaring this method in Player now (at the end) leaves playerPlayRandomIdle matching.
// The int argument is unused. One attack of the player on `enemy`: with a weight of 0 a ray from the
// player's chest to it must not be blocked (unless it is an AutoProp); the weapon of the attacking hand (the off-hand one while
// the feat 0x40000 is learned and the off-hand weapon is in use), its damage, the attack kind bits of the animation set, the
// slam bonus of the feat 0x20000, the Harm Touch spell; then the attack is resolved and the weapon effect told how it went.
float playerGetSlamDamageAdd(int rank);

// Rounds to the nearest whole number.
#define ROUND(x) ((int)((x) >= 0 ? (x) + 0.5f : (x) - 0.5f))

// Draft, 435/439 aligned, same size: only the scheduling differs, in the archery step retail loads damageMax into the register
// damageMin just freed (ours loads it earlier into a0; playerAttackEnemy's slam bonus has the same pair). Tried: addScaled
// helper, local lo/hi, unsigned p / rank variable (all worse). The feat id as an `int` parameter (not `long long`) put the `lui`
// of 0x40000 where retail has it. Both differences are one thing: retail keeps a store of the damage pair before the next
// load (sw damageMin before lw damageMax, sw damageMax before the reload of weapon->entry) where ours hoists the load. Also
// tried (2026-11-23): ref/pointer helpers, `int *d` into the pair (it is how the early part keeps &damageMin/&damageMax in
// s2/s3, but not this step), temporaries, a value-returning helper; the permuter (now able to parse Player) 104k random
// iterations and 80k with PERM_RANDOMIZE around the archery and off-hand blocks: nothing below its 135 base score.
// The player's attack rating and damage range from the weapon in hand (`flag` is passed on to getDamageRangeAll): the
// weapon's own range and attack bonus plus a quarter of strength (dexterity for bows), the archery and one/two-handed feat
// scales, an Ancestral Call aura of any player, then the Charm and Confuse-like status timers.
static inline int roundHalf(float v)
{
    return v >= 0.0f ? (int)(v + 0.5f) : (int)(v - 0.5f);
}

// playerGetFeatRank, inlined by the compiler here.
static inline int featRankOf(int p, int featId)
{
    if ((unsigned)p >= 5)
        return 0;
    PlayerGold *g = &player[p];
    for (int i = 0; i < 64; i++) {
        if (gSkillTree[g->charClass].nodes[i].props.featId == featId) {
            if (g->featRank[i] < 0)
                return 0;
            return g->featRank[i];
        }
    }
    return 0;
}

void Player::playerAttackEnemy(GameObject *enemy, int unused, float weight, int extraFlags)
{
    PlayerGold *g = &player[slot];
    int range[2];
    if (flags & 0x20000)
        return;
    if (weight == 0) {
        bool blocked = false;
        if (worldHitscan(world, pos + Point3(0, 0, 36.0f), enemy->pos - pos, 1.0f, 0) >= 0) {
            if (typeid(*enemy) != typeid(AutoProp))
                blocked = true;
        }
        if (blocked)
            return;
    }
    int weaponFlags = 0;
    int bonus = 0;
    int kind = 1;
    int hand = 0;
    item::description *weapon;
    if (g->equipped[0] && g->equipped[1] && featRankOf(slot, 0x40000) > 0 && (blowCount & 1)) {
        weapon = g->weaponSets[2];
        hand = 1;
    } else
        weapon = g->weaponSets[g->weaponSet];
    playerRecomputeDamage(weapon, 0);
    if (weapon) {
        kind = weapon->entry->flags;
        bonus = item::getAttackBonus(weapon);
        weaponFlags = (int)weapon->flags;
    }
    if (g->animSet == 1) {
        if ((float)(frameNm - actionFrame) >= 60.0f)
            kind |= 0x1000;
    }
    if (weight != 0)
        kind |= 0x80000;
    else
        kind |= g->animSet == 3 && (float)(frameNm - actionFrame) >= 60.0f ? 0x80000 : 0x40000;
    if (weapon) {
        if (g->animSet == 4 || weapon->entry->weaponKind == 6) {
            playerRecomputeDamage(0, 0);
            kind |= 0x200000;
        }
    }
    if (attackMode == 2) {
        kind |= 0x200000;
        float add = playerGetSlamDamageAdd(featRankOf(slot, 0x20000));
        g->damageMin += ROUND(g->damageMin * add);
        g->damageMax += ROUND(g->damageMax * add);
        if (enemy->flags & 0x20)
            doSlamEffect((Creature *)enemy);
    }
    if (weight != 0) {
        g->damageMin = ROUND(g->damageMin * weight);
        g->damageMax = ROUND(g->damageMax * weight);
    }
    range[0] = g->damageMin;
    range[1] = g->damageMax;
    SpellHarmTouch *touch = (SpellHarmTouch *)checkIfSpellIsRunning(typeid(SpellHarmTouch));
    if (touch) {
        touch->attack(enemy, &range[0], &range[1]);
        kind |= 0x200000;
    }
    if (gameAttackResolver(enemy, this, (float)range[0], (float)range[1], g->attack, bonus, weaponFlags, kind | extraFlags,
            weapon, 0)) {
        if (enemy->flags & 0x20) {
            long long state = ((Creature *)enemy)->flags64;
            if (state & 0x2000)
                player[slot].weaponEffect[hand].hitKind = 3;
            else if (state & 0x1000)
                player[slot].weaponEffect[hand].hitKind = 2;
            else if (state & 0x40000)
                player[slot].weaponEffect[hand].hitKind = 1;
            else
                player[slot].weaponEffect[hand].hitKind = 0;
            player[slot].weaponEffect[hand].phase = 5;
        }
    }
}

void Player::playerRecomputeDamage(item::description *weapon, int flag)
{
    PlayerGold *g = &player[slot];
    int strBonus = g->attr[0] / 4;
    int dexBonus = g->attr[2] / 4;
    g->damageMin = 1;
    g->damageMax = 2;
    g->attack = g->takenLevel * 20;
    if (weapon) {
        item::getDamageRangeAll(weapon, &g->damageMin, &g->damageMax, flag);
        g->attack += item::getAttackBonus(weapon);
        if (weapon->entry->weaponKind != 4 && weapon->entry->weaponKind != 6) {
            g->damageMin += strBonus;
            g->damageMax += strBonus;
            g->attack += strBonus;
        } else {
            g->damageMin += dexBonus;
            g->damageMax += dexBonus;
            g->attack += dexBonus;
        }
        float oneHand = 1.0f;
        float twoHand = 1.0f;
        if (playerGetSkillRank(slot, 0x3C))
            oneHand = playerGetSkillRank(slot, 0x3C) * 0.05f + 1.15f;
        if (playerGetSkillRank(slot, 0x3D))
            twoHand = playerGetSkillRank(slot, 0x3D) * 0.05f + 1.15f;
        if (weapon->entry->weaponKind == 4) {
            float scale = ((SkillArchery *)skills[48])->getDamageScale(playerGetSkillRank(slot, 0x30));
            g->damageMin += ROUND(g->damageMin * scale);
            g->damageMax += ROUND(g->damageMax * scale);
        }
        if (g->weaponSets[2]) {
            if (weapon->entry->flags == 1)
                oneHand *= (featRankOf(slot, 0x40000) * 2.0f + 60.0f) * 0.01f;
            else if (weapon->entry->flags == 8)
                twoHand *= (featRankOf(slot, 0x40000) * 2.0f + 60.0f) * 0.01f;
        }
        if (weapon->entry->flags == 1) {
            g->damageMin = (int)(g->damageMin * oneHand + 0.5f);
            g->damageMax = (int)(g->damageMax * oneHand + 0.5f);
        } else if (weapon->entry->flags == 8) {
            g->damageMin = (int)(g->damageMin * twoHand + 0.5f);
            g->damageMax = (int)(g->damageMax * twoHand + 0.5f);
        }
    } else {
        g->damageMin = strBonus + 1;
        g->damageMax = strBonus + 2;
        g->attack = g->takenLevel * 20 + strBonus;
    }
    float boost = 0;
    for (int i = 0; i < nmPlayersAlive; i++) {
        SpellAncestralCall *aura = (SpellAncestralCall *)player[playersAlive[i]].creature->checkIfSpellIsRunning(
            typeid(SpellAncestralCall));
        if (aura) {
            float amount;
            if (aura->posInAura(&pos, &amount, 0) || aura->caster == this) {
                if (boost < amount)
                    boost = amount;
            }
        }
    }
    if (boost != 0) {
        g->damageMin = ROUND(g->damageMin * boost);
        g->damageMax = ROUND(g->damageMax * boost);
        g->attack = ROUND(g->attack * boost);
    }
    if (timers[2]) {
        g->damageMin = (int)(g->damageMin * 1.5f);
        g->damageMax = (int)(g->damageMax * 1.5f);
        g->attack = (int)(g->attack * 1.5f);
    }
    if (timers[4]) {
        g->damageMin = (int)(g->damageMin * 1.2f);
        g->damageMax = (int)(g->damageMax * 1.2f);
        g->attack = (int)(g->attack * 1.2f);
    }
}

// The effect when the player rises from the dead: the recall key is locked for a while, a light flashes on the player, a sound
// plays, and a spray of particles bursts from the surface of the model (one more burst for every `D_004804DC` of cubed shadow-
// point scale).
void Player::resurectEffect()
{
    if (netNetworkMode)
        riseTime = 0x5A;
    else
        riseTime = 0x3C;
    if (recallOn)
        riseTime = 1;
    flags |= 2;
    void *mem = blockAlloc(sizeof(LightEffect));
    if (mem)
        new (mem) LightEffect(pos + Point3(0.0f, 0.0f, 36.0f), 128.0f, 128.0f, 256.0f, -50.0f, 0.0f, 0.0f, 0.0f, 0.0f, 240.0f, 120.0f, 0.0f,
            riseTime * 0.016666666f);
    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_cas_curelw.anm"), player[slot].creature, 1.0f);
    static ParticleDef resurectParticle(0x46, 0x53, 0x4A, 0x23, 0x1F, 0x2B, 0x4B, 0x37, 0.0f, 19.6f, 0.0f, 3, 1, 8, 0);
    _modelHeader *model = modelHeader;
    int n = modelGetNmShadowPoints(model);
    float acc = 0.0f;
    for (int i = 0; i < n; i++) {
        Point3 sp;
        float sf;
        modelGetShadowPos(model, &animation, pos, heading, i, &sp, &sf, 0, 1.0f);
        acc += sf * sf * sf;
        while (0.0f < acc) {
            acc -= 8.09e+10f;
            float scale = sf * 0.00001f * 35.35f;
            Point3 q(((float)(int)eRand() * (1.0f / 65536.0f) - 0.5f) * scale, ((float)(int)eRand() * (1.0f / 65536.0f) - 0.5f) * scale, ((float)(int)eRand() * (1.0f / 65536.0f) - 0.5f) * scale);
            q += sp;
            Point3 to = q + randomPoint(this) * 40.963f;
            Point3 vel = (to - q) * -0.28089887f * 0.5f;
            P_AddParticle(&resurectParticle, &to, &vel, (float)(int)eRand() * (1.0f / 65536.0f) * 0.4f);
        }
    }
}

// Plays a player's animation for `dt`, slowed by the slow effect.
inline int advanceSlowed(Player *p, float dt, Point3 *at)
{
    if ((unsigned char)(p->slowPct - 1) < 60)
        return animAdvanceAnimationTime(&p->animation, dt * (float)(60 - p->slowPct) * 0.016666666f, at, &p->vel, 0);
    return animAdvanceAnimationTime(&p->animation, dt, at, &p->vel, 0);
}

// Plays the animation for `dt` (slowed by the slow effect) and turns the velocity it produced to the player's heading.
int Player::playerAdvanceAnimation(float dt)
{
    Point3 *at = &pos;
    if (flags & 0x200000)
        at = 0;
    int result = advanceSlowed(this, dt, at);
    float c = icos(heading - 0x4000);
    float s = isin(heading - 0x4000);
    float x = vel.x;
    float y = vel.y;
    vel.x = -x * c + y * s;
    vel.y = -x * s - y * c;
    return result;
}

// A random point in the unit sphere from the shared random numbers.
inline void syncInSphere(Point3 *p)
{
    do {
        p->x = (float)syncRand() * (1.0f / 65536.0f) * 2.0f - 1.0f;
        p->y = (float)syncRand() * (1.0f / 65536.0f) * 2.0f - 1.0f;
        p->z = (float)syncRand() * (1.0f / 65536.0f) * 2.0f - 1.0f;
    } while (p->x * p->x + p->y * p->y + p->z * p->z > 1.0f);
}

// The sparks of a blocked blow: kind 0 (the first call, with its sound) sprays 50 sparks from the middle of the player's two
// hands; kinds 1 and 2 (blue, red) throw five sparks from each point of the model.
void Player::playerBlockSparks(int kind)
{
    char name[0x40];
    if (kind == 0) {
        sprintf(name, "hit_mtlplate_slash_miss.anm");
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), player[slot].creature, 1.0f);
    }
    Point3 at, a, b;
    modelGetCharAttachmentPos(modelHeader, pos, heading, &animation, 0, &a, 0, 1.0f);
    modelGetCharAttachmentPos(modelHeader, pos, heading, &animation, 1, &b, 0, 1.0f);
    at.x = (a.x + b.x) * 0.5f;
    at.y = (a.y + b.y) * 0.5f;
    at.z = (a.z + b.z) * 0.5f;
    Point3 vel, v;
    if (kind == 0) {
        vel.x = icos(heading) * 10.0f;
        vel.y = isin(heading) * 10.0f;
        vel.z = 10.0f;
        for (int i = 0; i < 50; i++) {
            inSphere(this, &v);
            v.x *= 5.0f;
            v.y *= 5.0f;
            v.z *= 5.0f;
            vel += v;
            P_AddParticle(&trailParticleSpark, &at, &vel, 0.0f);
        }
        return;
    }
    int n = modelGetNmShadowPoints(modelHeader);
    if (!n)
        return;
    for (int i = 0; i < n; i++) {
        Point3 hit;
        float w;
        modelGetShadowPos(modelHeader, &player[slot].creature->animation, pos, heading, i, &hit, &w, 0, 1.0f);
        at = hit;
        Point3 middle = pos + Point3(0.0f, 0.0f, 36.0f);
        for (int k = 4; k >= 0; k--) {
            vel = (hit - middle) * 0.349f;
            syncInSphere(&v);
            v *= 4.77f;
            vel += v;
            if (kind == 1)
                P_AddParticle(&blueSpark, &at, &vel, (float)syncRand() * (1.0f / 65536.0f) * 0.1f);
            else if (kind == 2)
                P_AddParticle(&redSpark, &at, &vel, (float)syncRand() * (1.0f / 65536.0f) * 0.1f);
        }
    }
}

extern char interfaceOn;
extern void *invGrid;
char scriptGetGameState(char *name);
void scriptSetGameState(char *name, int value);
unsigned short *textGetString(char *id);
void multiHudAddHelpMessage(int p, unsigned short *title, unsigned short *text, int second);
int netPlayerIsLocal(int p);
void msgInventoryGridDropItem(int p, int f22, char category, int x, int y, int d, int page);
void removeItemFromInventory(int player, int index, int page, int drop);
int hudGetFadeIconPos(int p, int which);
// The smaller of the two, as retail's instruction has it (min.s with the constant first, as in animationstate.cpp and camera.cpp).
inline float lesser(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a < b ? a : b;
#else
    asm("min.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}

// Each step is set to the most it can be and then lowered to 1/480 of the whole (retail has min.s with the limit as first operand, 0x1a8400, 0x1a8408). The first
// store leaves no instruction, but the registers show that 0.5 was stored: without it nine instructions have others, in the USA and in Europe.
// Drinks a health (kind 0 and 2-4) or mana (kind 1 and 5-7) potion from the third inventory page. Kinds 0 and 1 pick the
// potion that fits what is missing, else the best one carried.
void Player::drinkPotion(int kind, int b, int c, int d)
{
    if (flags & 0x20000)
        return;
    PlayerGold *g = &player[slot];
    if (g->hp <= 0.0f)
        return;
    float hpTotal = g->hp + g->hpv.healthPool;
    float energyTotal = g->energy.current + g->energy.pool;
    float step = g->hpv.maxHp * (1.0f / 480.0f);
    g->healthPoolStep = 0.49999999f;
    g->healthPoolStep = lesser(g->healthPoolStep, step);
    step = g->energy.max * (1.0f / 480.0f);
    g->energyPoolStep = 0.49999999f;
    g->energyPoolStep = lesser(g->energyPoolStep, step);
    if (kind >= 2 && !scriptGetGameState("PLAY_firstDrink")) {
        scriptSetGameState("PLAY_firstDrink", 1);
        unsigned short *title = textGetString("HelpfulHint");
        unsigned short *text = textGetString("TutPotionUseBody");
        multiHudAddHelpMessage(slot, title, text, 0);
    }
    if (kind == 0) {
        if (g->hpv.maxHp <= hpTotal)
            return;
        int found[9];
        for (int n = 0; n < 9; n++)
            found[n] = -1;
        static char *potionType[9] = {
            "leshealingpotion", "smallhealpotion", "minorhealpotion", "healingpotion", "largehealpotion",
            "greathealpotion", "exhealingpotion", "gianthealpotion", "fullhealpotion"};
        for (int i = 0; i < 9; i++) {
            for (int j = 0; j < g->pages[2].used; j++) {
                if (!strcmp(g->pages[2].slots[j].entry->name, potionType[i]))
                    found[i] = j;
            }
        }
        int k;
        if (kind == 0) {
            k = (int)(g->hpv.maxHp - hpTotal + 1.0f) / 60;
            if (k > 8)
                k = 8;
            if (found[k] < 0) {
                k = -1;
                for (int n = 8; n >= 0; n--) {
                    if (found[n] >= 0) {
                        k = n;
                        break;
                    }
                }
            }
        } else {
            k = 4 - kind;
        }
        if (k != -1) {
            g->hpv.healthPool += (float)(k + 1) * 60.0f;
            if (g->hpv.maxHp < g->hp + g->hpv.healthPool)
                g->hpv.healthPool = g->hpv.maxHp - g->hp;
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_cas_curelw.anm"), player[slot].creature, 1.0f);
            if (interfaceOn && netPlayerIsLocal(slot) && invGrid) {
                msgInventoryGridDropItem(slot, ((ItemGrid *)invGrid)[slot][2].cell[b][c].pad22, ((ItemGrid *)invGrid)[slot][2].cell[b][c].entry->category, b, c, d, 2);
            } else {
                int j = found[k];
                if (--g->pages[2].slots[j].quantity == 0)
                    removeItemFromInventory(slot, j, 2, 0);
            }
            int left = playerGetPotionsLeft(slot, 0);
            if (left >= 1 && left <= 5) {
                fadeTimer[slot][4] = 240;
                fadeIconY[slot][4] = hudGetFadeIconPos(slot, 4);
            }
            playerRecomputeWeight(slot);
        } else {
            fadeTimer[slot][1] = 120;
            fadeIconY[slot][1] = hudGetFadeIconPos(slot, 1);
        }
    } else {
        if (g->energy.max <= energyTotal)
            return;
        int found[9];
        for (int n = 0; n < 9; n++)
            found[n] = -1;
        static char *potionType[9] = {
            "lesrejuvpotion", "smallrejuvpotion", "minorrejuvpotion", "rejuvpotion", "largerejuvpotion",
            "greatrejuvpotion", "exrejuvpotion", "giantrejuvpotion", "fullrejuvpotion"};
        for (int i = 0; i < 9; i++) {
            for (int j = 0; j < g->pages[2].used; j++) {
                if (!strcmp(g->pages[2].slots[j].entry->name, potionType[i]))
                    found[i] = j;
            }
        }
        int k;
        if (kind == 1) {
            k = (int)(g->energy.max - energyTotal + 1.0f) / 60;
            if (k > 8)
                k = 8;
            if (found[k] < 0) {
                k = -1;
                for (int n = 8; n >= 0; n--) {
                    if (found[n] >= 0) {
                        k = n;
                        break;
                    }
                }
            }
        } else {
            k = 7 - kind;
        }
        if (k != -1) {
            g->energy.pool += (float)(k + 1) * 60.0f;
            if (g->energy.max < g->energy.current + g->energy.pool)
                g->energy.pool = g->energy.max - g->energy.current;
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_cas_curelw.anm"), player[slot].creature, 1.0f);
            if (interfaceOn && netPlayerIsLocal(slot) && invGrid) {
                msgInventoryGridDropItem(slot, ((ItemGrid *)invGrid)[slot][2].cell[b][c].pad22, ((ItemGrid *)invGrid)[slot][2].cell[b][c].entry->category, b, c, d, 2);
            } else {
                int j = found[k];
                if (--g->pages[2].slots[j].quantity == 0)
                    removeItemFromInventory(slot, j, 2, 0);
            }
            int left = playerGetPotionsLeft(slot, 1);
            if (left >= 1 && left <= 5) {
                fadeTimer[slot][5] = 240;
                fadeIconY[slot][5] = hudGetFadeIconPos(slot, 5);
            }
            playerRecomputeWeight(slot);
        } else {
            fadeTimer[slot][2] = 120;
            fadeIconY[slot][2] = hudGetFadeIconPos(slot, 2);
        }
    }
}

// How many potions of the nine kinds of mana (`mana` = 1) or health potions player `p` carries on the third inventory page.
int playerGetPotionsLeft(int p, int mana)
{
    static char *potionType[18] = {
        "fullrejuvpotion", "giantrejuvpotion", "exrejuvpotion", "greatrejuvpotion", "largerejuvpotion",
        "rejuvpotion", "minorrejuvpotion", "smallrejuvpotion", "lesrejuvpotion", "fullhealpotion",
        "gianthealpotion", "exhealingpotion", "greathealpotion", "largehealpotion", "healingpotion",
        "minorhealpotion", "smallhealpotion", "leshealingpotion"};  // .1289
    int left = 0;
    int first = mana ? 0 : 9;
    PlayerGold *g = &player[p];
    for (int i = first; i < first + 9; i++) {
        for (int j = 0; j < g->pages[2].used; j++) {
            PlayerGold::InvEntry *d = g->invEntry(2, j);
            if (!strcmp(d->item.entry->name, potionType[i]))
                left += d->item.quantity;
        }
    }
    if (mana == 1)
        manaPotionsLeft[p] = left;
    else
        healthPotionsLeft[p] = left;
    return left;
}

// A weapon thrown by a player: it spins at 2000 (the other way when `f` is 0) and is linked to its owner.
playerProjectile::playerProjectile(_modelHeader *model, _texture *tex, Point3 at, Point3 dir, int h, Creature *owner,
                                   _vagHeader *shot, _vagHeader *hit, int a, int b, int c, int d, int e, char f,
                                   item::description *desc)
    : MissileWeapon(0, model, tex, at, dir, h, owner, shot, hit, a, b, c, d, e, 4, desc)
{
    f1C8 = 2000;
    f1CA = f;
    if (!f)
        f1C8 = -2000;
    if (owner)
        listOnewayLink(&f1C4, &owner->list00, owner);
}

// Quick spell selection: unless the spell button is held, the player is in state 5 or a step is already waiting, the up and
// down buttons ask for the previous or the next spell.
void Player::playerNewQuickSpellToggle(struct pad *p)
{
    PlayerGold *g = &player[slot];
    if (p->buttons & spellButton1[slot])
        return;
    if (((Player *)player[slot].creature)->action == PLAYER_SPECIAL_ATTACK)
        return;
    if (g->quickSpellStep)
        return;
    int pressed = p->pressed;
    if (pressed & spellButtonUp[slot])
        g->quickSpellStep = -1;
    else if (pressed & spellButtonDown[slot])
        g->quickSpellStep = 1;
}

// Dodging: the weapon-toggle button went down while the block button is held.
void Player::playerEvadeHandler(struct pad *p)
{
    if (levelFlags & 0x10000000)
        return;
    if (!canEvade)
        return;
    if ((p->pressed & weaponToggleButton[slot]) && (p->buttons & blockButton[slot])) {
        action = PLAYER_EVADING;
        int set = player[slot].animSet;
        evadeTime = 0x2F;
        AnimationHeader *evade = (AnimationHeader *)resources[set * 13 + 20].anim;
        animAddOneShot(&animation, evade, 0.1f, 0.3f, 0x808);
    }
}

// Whether the animation `name` of the player's resources is playing in one of its animation slots.
int Player::playerIsAnimPlaying(char *name)
{
    void *anim = lumpFindResource((char *)resources->id, name);
    for (int i = 0; i < animation.count; i++) {
        if (animation.slots[i].anim == anim)
            return 1;
    }
    return 0;
}

// The colour (ABGR) of the map marker of player `p`, with `alpha` as its alpha.
unsigned playerGetMarkerColor(int p, int alpha)
{
    if (p == 0)
        return alpha << 24 | 0x3A2FB6;
    if (p == 1)
        return alpha << 24 | 0x1ED918;
    if (p == 2)
        return alpha << 24 | 0x21DBD8;
    if (p == 3)
        return alpha << 24 | 0xD13D47;
    return alpha << 24 | 0x808080;
}

// The rank of skill `id` of player `p`, 0 when it is not learned.
int playerGetSkillRank(int p, int id)
{
    PlayerGold *g = &player[p];
    for (int i = 0; g->skills[i].id != -1; i++) {
        if (g->skills[i].id == id)
            return g->skills[i].rank;
    }
    return 0;
}

// Sets the rank of skill `id`, adding the skill at the end of the list when it is new.
void playerSetSkillRank(int p, int id, int rank)
{
    PlayerGold *g = &player[p];
    int i;
    for (i = 0; g->skills[i].id != -1; i++) {
        if (g->skills[i].id == id) {
            g->skills[i].rank = rank;
            return;
        }
    }
    g->skills[i].id = id;
    g->skills[i].rank = rank;
}

float playerGetSlamDamageAdd(int level)
{
    return ((float)(level - 1) * 9.999901f + 99.99954f) * 0.01f;
}

// Whether no local player is alive (the game is over for this machine).
int playerNetDead(void)
{
    for (int i = 0; i < nmPlayersAlive; i++) {
        if (netPlayerIsLocal(playersAlive[i]))
            return 0;
    }
    return 1;
}

// Whether the first local player alive is busy (flag 0x400000 of its creature).
int playerLocalPlayerBusy(void)
{
    for (int i = 0; i < nmPlayersAlive; i++) {
        if (netPlayerIsLocal(playersAlive[i])) {
            Creature *c = player[playersAlive[i]].creature;
            unsigned busyFlag = 0x400000;
            return (c->flags & busyFlag) != 0;
        }
    }
    return 0;
}

// Draws a thrown weapon of a player: spun by f1C8 around the x axis; the weapon's effects run first unless f1CA is set.
void playerProjectile::msg_draw()
{
    Matrix34 mat;
    matMakeTransYaw(&mat, pos, heading);
    matRot(&mat, 0, f1C8);
    if (!f1CA) {
        if (firstDraw) {
            firstDraw = 0;
            fxRunWeapon(weapon, model, (fxWeaponState *)&weaponState, pos, heading, 0, 0, 0.0f, 0, 0,
                        1.0f, &mat);
        } else {
            fxRunWeapon(weapon, model, (fxWeaponState *)&weaponState, pos, heading, 0, 0, 1.0f, 1, 0,
                        1.0f, &mat);
        }
    }
    modelDraw(model, texture, 3, pos, &mat, 0, -1, 0, 0);
}

// Picks the enemy the player is most nearly facing within `r`: in front of them (cosine of at least 0.5), in sight (nothing in
// the way of a hitscan from the player's chest), and the nearest once the angle is taken off the distance.
void Player::playerFindTarget(float r)
{
    float best = 1e13f;
    int bestIdx = -1;
    Point3 fwd(icos(heading), isin(heading), 0.0f);
    Point3 lo(pos.x - r, pos.y - r, pos.z - 72.0f);
    Point3 hi(pos.x + r, pos.y + r, pos.z + 72.0f);
    GameObject *list[256];
    objectFindInBox(lo, hi, list, 256);
    listDestroy(&sweepTargets);
    for (int i = 0; list[i]; i++) {
        GameObject *o = list[i];
        if (o == this)
            continue;
        if (o->flags & 0x49)
            continue;
        if (!(o->flags & 0x20))
            continue;
        if (((Creature *)o)->charmTimer)
            continue;
        Point3 d(o->pos.x - pos.x, o->pos.y - pos.y, 0.0f);
        float len = sqrtf(::dot(d, d));
        Point3 n = d * (1.0f / len);
        float dot = ::dot(n, fwd);
        if (dot < 0.5f)
            continue;
        float dist = len - o->radius;
        if (dist >= r)
            continue;
        float score = dist - dot * 32.0f;
        if (worldHitscan(world, pos + Point3(0.0f, 0.0f, 36.0f), o->pos - pos, 1.0f, 0) >= 0.0f)
            continue;
        if (score > best)
            continue;
        best = score;
        bestIdx = i;
    }
    listDestroy(&enemies);
    if (bestIdx != -1)
        listOnewayLink(&enemies, &list[bestIdx]->list00, list[bestIdx]);
}

// Switches between the two weapon sets (toggle button; backwards when pressed with no request pending) and equips the first
// set that has an item, then recomputes the damage. While block is held the weapons are not touched when one is in use.
void Player::playerNewQuickToggle(struct pad *p)
{
    PlayerGold *g = &player[slot];
    int busy;
    int tries = 0;
    if (action == PLAYER_EVADING || action == PLAYER_BLOCKING)
        g->weaponToggle = 0;
    if (p->buttons & blockButton[slot]) {
        if (playerCanBlock(slot, action))
            return;
    }
    if (!(levelFlags & 0x10000000)) {
        if ((unsigned)(action - 2) >= 2) {
            if (p->pressed & weaponToggleButton[slot])
                g->weaponToggle = 1;
        }
        if (action == PLAYER_IDLE) {
            if (g->weaponToggle) {
                g->weaponToggle = 0;
                do {
                    g->weaponSet++;
                    if (g->weaponSet >= 2)
                        g->weaponSet = 0;
                    tries++;
                } while (!g->weaponSets[g->weaponSet] && tries < 3);
            } else if (p->pressed & weaponToggleButton[slot]) {
                busy = 1;
                do {
                    g->weaponSet--;
                    if (g->weaponSet < 0)
                        g->weaponSet = 1;
                    tries++;
                } while (!g->weaponSets[g->weaponSet] && tries < 3);
            }
            int active = g->weaponSet;
            item::description *set = g->weaponSets[active];
            if (set) {
                if (g->equipped[2] != set && g->equipped[0] != set)
                    equipItem(slot, set, 0);
                if (active == 0) {
                    item::description *off = g->weaponSets[2];
                    if (off && g->equipped[1] != off)
                        equipItem(slot, off, 0);
                }
            }
        }
    }
    playerRecomputeDamage(g->weaponSets[g->weaponSet], 1);
}

// Picks the animation that follows the last attack animation (lastAttackAnim, 1-5) for an attack of kind `type` (0 light, 1 and 5 heavy,
// 2 and 3 ranged, 7 special): a table of transitions, some of them chosen by chance (r is a 16-bit random number); the
// characters of texture set 9 have their own transitions.
void Player::playerFindRandomAttackAnim(int type)
{
    int r = syncRand() % 0x10000;
    if (player[slot].texIndex == 9) {
        if (type == 5) {
            if (lastAttackAnim == 1)
                lastAttackAnim = 2;
            else if (lastAttackAnim == 2)
                lastAttackAnim = 3;
            else if (lastAttackAnim == 3)
                lastAttackAnim = 1;
        } else if (type == 0) {
            if (lastAttackAnim == 1) {
                if (r < 0x5555)
                    lastAttackAnim = 2;
                else if (r <= 0xAAA9)
                    lastAttackAnim = 3;
                else
                    lastAttackAnim = 5;
            } else if (lastAttackAnim == 2) {
                if (r < 0x7FFF)
                    lastAttackAnim = 1;
                else
                    lastAttackAnim = 3;
            } else if (lastAttackAnim == 3) {
                lastAttackAnim = 4;
            } else if (lastAttackAnim == 4) {
                if (r < 0x7FFF)
                    lastAttackAnim = 2;
                else
                    lastAttackAnim = 5;
            } else if (lastAttackAnim == 5) {
                lastAttackAnim = 4;
                if (r >= 0x5555) {
                    if (r <= 0xAAA9)
                        lastAttackAnim = 3;
                    else
                        lastAttackAnim = 1;
                }
            }
        } else if (type == 1) {
            if (lastAttackAnim == 1)
                lastAttackAnim = 2;
            else if (lastAttackAnim == 2) {
                if (r < 0x7FFF)
                    lastAttackAnim = 1;
                else
                    lastAttackAnim = 3;
            } else if (lastAttackAnim == 3)
                lastAttackAnim = 2;
        }
    }
    if (type == 0 && player[slot].texIndex != 9) {
        if (lastAttackAnim == 1) {
            lastAttackAnim = r < 0x7FFF ? 2 : 4;
        } else if (lastAttackAnim == 2) {
            if (r < 0x5555)
                lastAttackAnim = 1;
            else if (r <= 0xAAA9)
                lastAttackAnim = 3;
            else
                lastAttackAnim = 5;
        } else if (lastAttackAnim == 3) {
            lastAttackAnim = r < 0x7FFF ? 2 : 4;
        } else if (lastAttackAnim == 4) {
            if (r < 0x5555)
                lastAttackAnim = 1;
            else if (r <= 0xAAA9)
                lastAttackAnim = 3;
            else
                lastAttackAnim = 5;
        } else {
            lastAttackAnim = r < 0x7FFF ? 2 : 4;
        }
    } else if (type == 2 || type == 3) {
        if (lastAttackAnim == 1) {
            lastAttackAnim = r < 0x7FFF ? 2 : 4;
        } else if (lastAttackAnim == 2) {
            lastAttackAnim = r < 0x7FFF ? 1 : 3;
        } else if (lastAttackAnim == 3) {
            lastAttackAnim = r < 0x7FFF ? 2 : 4;
        } else if (lastAttackAnim == 4) {
            lastAttackAnim = r < 0x7FFF ? 1 : 3;
        }
    } else if ((type == 5 || type == 1) && player[slot].texIndex != 9) {
        if (lastAttackAnim == 1 || lastAttackAnim == 3)
            lastAttackAnim = 2;
        else if (lastAttackAnim == 2)
            lastAttackAnim = r < 0x7FFF ? 1 : 3;
    } else if (type == 7) {
        if (lastAttackAnim == 1)
            lastAttackAnim = 2;
        else
            lastAttackAnim = 1;
    }
}

// In a game of several players, draws a pulsing ring of sprites in the player's colour around their feet (it blinks black
// when their health is under a third).
void Player::maybeDrawMultiPlayerMarkers()
{
    if (vehicle || nmPlayers == 1 || !gameMultiPlayerMarkersOn)
        return;
    if (netGetCameraCustomControl(slot) && !(flags & 0x400000))
        return;
    if (DLG_Active())
        return;
    if (player[slot].hp <= 0)
        return;
    Point3 at, off;
    off.z = 0;
    float degrees = 182.04444f;
    float pulse = isin((slot * 500 + frameNm % 0x10000) * 0x232);
    float radius = pulse + 20.0f;
    int alpha = (int)(pulse * 14.0f + 57.0f);
    _texture *tex = haloTexture5;
    int r, gr, b;
    if (player[slot].hp / player[slot].hpv.maxHp < 0.3333f && (frameNm & 2)) {
        r = b = gr = 0;
    } else if (slot == 0) {
        r = 0xB6;
        b = 0x3A;
        gr = 0x2F;
    } else if (slot == 1) {
        r = 0x18;
        b = 0x1E;
        gr = 0xD9;
    } else if (slot == 2) {
        r = 0xD8;
        b = 0x21;
        gr = 0xDB;
    } else {
        r = 0x47;
        b = 0xD1;
        gr = 0x3D;
    }
    for (int i = 0; i < 360; i += 8) {
        short angle = (short)(int)(i * degrees);
        off.x = radius * isin(angle);
        off.y = radius * icos(angle);
        vecAdd(&at, &pos, &off);
        P_FaceSprite(at, 6.0f, 1822.0f, r, gr, b, alpha, tex, 0, 0);
    }
}

// The timed attributes of worn items (types 0x15, 0x16 and 0x18) count down in their last halfword.
inline int timedValue(item::description *d, int type)
{
    for (int i = 0; i < 4; i++) {
        if (attributesOf(d)->typeRef(i) == type)
            return d->attributes[i].value;
    }
    return 0;
}

inline int timedV1(item::description *d, int type)
{
    for (int i = 0; i < 4; i++) {
        if (attributesOf(d)->typeRef(i) == type)
            return d->attributes[i].v1;
    }
    return 0;
}

inline int timedV2(item::description *d, int type)
{
    for (int i = 0; i < 4; i++) {
        if (attributesOf(d)->typeRef(i) == type)
            return d->attributes[i].v2;
    }
    return 0;
}

// Stores the attribute in the slot that already holds `type`, else in the first free one.
inline void setTimedAttribute(item::description *d, int type, int value, int v1, int v2)
{
    for (int i = 0; i < 4; i++) {
        if (attributesOf(d)->typeRef(i) == -1 || attributesOf(d)->typeRef(i) == type) {
            attributesOf(d)->typeRef(i) = type;
            d->attributes[i].value = value;
            d->attributes[i].v1 = v1;
            d->attributes[i].v2 = v2;
            return;
        }
    }
}

inline void clearAttribute(item::description *d, int type)
{
    for (int i = 0; i < 4; i++) {
        if (attributesOf(d)->typeRef(i) == type)
            attributesOf(d)->typeRef(i) = -1;
    }
}

// One tick of a timed attribute: the remaining time drops by one, and the attribute goes away when it runs out. All three share `left`.
#define TICK(type) \
    left = timedV2(d, type); \
    if (left > 0) { \
        left--; \
        int value = timedValue(d, type); \
        int v1 = timedV1(d, type); \
        setTimedAttribute(d, type, value, v1, left); \
        if (left <= 0) \
            clearAttribute(d, type); \
    }

// Counts down the timed effects on the items the player wears.
void Player::playerProcessEffectTimers()
{
    if (flags & 0x20000)
        return;
    PlayerGold *g = &player[slot];
    int i = 0;
    while (1) {
        item::description *d = g->equipped[i];
        if (d && d->entry) {
            int left;
            TICK(0x15)
            TICK(0x16)
            TICK(0x18)
        }
        i++;
        if (i >= 16)
            break;
    }
}

// The ground slam: sparks fly from points on the player's model towards points on the victim's.
void Player::doSlamEffect(Creature *other)
{
    int nSrc = modelGetNmShadowPoints(modelHeader);
    int nDst = modelGetNmShadowPoints(other->getModel());
    AnimationState *mine, *his;
    Point3 *here, *there;
    mine = &animation;
    here = &pos;
    his = &other->animation;
    there = &other->pos;
    for (int i = 0; i < 100; i++) {
        Point3 dir, from, to;
        float f0, f1;
        modelGetShadowPos(modelHeader, mine, *here, heading, syncRand() % nSrc, &from, &f0, 0, 1.0f);
        modelGetShadowPos(other->getModel(), his, *there, other->heading, syncRand() % nDst, &to, &f1, 0, 1.0f);
        Point3 *pto = &to;
        dir.x = pto->x - from.x;
        dir.y = to.y - from.y;
        dir.z = to.z - from.z;
        float inv = 1.0f / sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
        dir.x *= inv;
        dir.y *= inv;
        dir.z *= inv;
        dir.x *= 30.0f;
        dir.y *= 30.0f;
        dir.z *= 30.0f;
        P_AddParticle(&playerSlamParticle, &to, &dir, 0.0f);
    }
}

// Reads the recall key of every local player: pressing the action button together with button 0x100 calls the recall menu, as
// long as nothing else (a pause, a dialog, a jump gate, a camera cut...) has the player's attention.
void playerCheckRecallHotKey(void)
{
    for (int i = 0; i < localNmPlayersAlive; i++) {
        int p = localPlayersAlive[i];
        Player *pl = (Player *)player[p].creature;
        if (gameControlPaused)
            continue;
        if (gameIsPaused())
            continue;
        if (DLG_Active())
            continue;
        if (pl->riseTime)
            continue;
        if (recallOn)
            continue;
        if (hudNetWaiting)
            continue;
        if (netGetCameraCustomControl(p))
            continue;
        if (engineTaskActive("jumpgate"))
            continue;
        if (engineTaskActive("pausemenu"))
            continue;
        if (pl->vehicle)
            continue;
        if (pl->flags & 0x400000)
            continue;
        if (!(netLocalPad[p].buttons & actionButton[p]))
            continue;
        if (!(netLocalPad[p].pressed & 0x100))
            continue;
        msgHudRecall(p);
    }
}

// Brings player `p` back to life at `at`: the old player object is replaced by a new one built on a free spot nearby, facing a
// random way, with half of its maximum health.
void playerRaisePlayer(int p, Point3 at)
{
    if (netPlayerIsLocal(p))
        gameNetKick(1);
    delete (Creature *)player[p].creature;
    Player *np = (Player *)blockAlloc(sizeof(Player));
    if (np)
        new (np) Player(objectFindEmptySpot(at, 0x60, 0x18, 0), syncRand(), p, 0);
    player[p].hp = player[p].hpv.maxHp * 0.5f;
    ((Player *)player[p].creature)->resurectEffect();
}
