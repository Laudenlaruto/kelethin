// main/Player's msg_run, in a file of its own: it names parts of the classes that player.cpp does not use.
#define PLAYER_RUN
#include "spells.h"
#include "net.h"
#include "item.h"
#include "gameobject.h"
#include "player.h"
#include "pad.h"
#include "vec.h"
#include "insphere.h"
#include "particle.h"

extern "C" int strcmp(const char *a, const char *b);
extern "C" char *strstr(const char *s, const char *sub);
extern "C" int sprintf(char *dst, const char *fmt, ...);
#ifndef FAYDARK_PC
extern "C" float sqrtf(float);
#endif
extern "C" float powf(float, float);
float icos(int a);
extern int playersAlive[4];
int netPlayerIsLocal(int player);
void objectFindInBox(Point3 lo, Point3 hi, GameObject **out, int max);
float isin(int a);
extern PlayerGold player[];
extern int nmPlayers, nmPlayersAlive;
extern int frameNm;
extern unsigned int asyncRandState;
extern int levelFlags;
extern int gamePause, gameControlPaused;
extern char cutMode, recallOn, hudNetWaiting, netNetworkMode, cheatOn;
extern char levelName[];
extern int cheatInvulnerability;
extern float gameDeathHeight;
extern float gamePlayerLightAttenuate;
extern int experienceTable[];
extern struct pad pad[4];
extern struct pad zeroPad_007CC570;     // a pad with nothing pressed
extern float lightIntensity[];          // per player: the glow of the spell effect and how fast it changes
extern float lightInc[];
extern int spellAlpha[];                // the effect's opacity
extern int spellAlphaInc[];
extern int castLightColor[4][4];           // per player: the colours (r, g, b and the light's fourth) of the spell effect's light and halo
extern int haloColor[4][4];
extern int healthPotionButton[4], energyPotionButton[4], spellButton1[4], spellButton2[4], blockButton[4], attackButton[4];
extern int hudQuickSpellOn[];
extern int fadeTimer[4][7], fadeIconY[4][7];     // per player: how long each of the icons beside the meters is still shown, and where
extern struct _worldHeader *world;

int DLG_Active(void);
short DLG_GetPlayerYaw(Point3 *p);
int gameIsPaused(void);
int netGetCameraCustomControl(int player);
int netPlayerIsConnected(int who);
int engineTaskActive(char *name);
void playerPlaySound(int slot, int sound);
int playerCanBlock(int p, int action);
int playerGetSkillRank(int p, int skill);
void padBigRumble(int pad, float strength, float power);
short lerpShortRot(short a, short b, float t, float f1, float f2);
void addEffect(int kind, Point3 at);
void lightUpdatePosition(Light *l);
void lightActivate(Light *l);
void lightDeactivate(Light *l);
void objectUpdateInGrid(GameObject *o);
void objectRadialDamage(GameObject *source, Point3 pos, int maxDamage, float inner, float outer, int kind, int minDamage, int from);
void *lumpFindResource(char *lump, char *name);
void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);
int worldPerturbWater(struct _worldHeader *w, Point3 at, float radius, float strength);
void soundStopSound(int id);
void listDestroy(ListHead *head);
void objectGetSortedCreatureList(Point3 at, short heading, float range, float cone, ListHead *out, Creature *except);
void removeItemFromInventory(int player, int index, int page, int drop);
void playerRecomputeWeight(int p);
int scriptStart(char *name);
int animFindComponentWithFlags(AnimationState *a, int flags);
int playerGetFeatRank(int p, long long featId);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float in, float out, int mode);
unsigned short *textGetString(char *name);
void hudSetInfoMessage(unsigned short *text, int time, int slot, char always);
int hudGetFadeIconPos(int slot, int which);
void playerDrawTargettingLine(int slot);
float padGetAnalogButton(struct pad *p, int button);
void modelGetCharAttachmentPos(_modelHeader *m, Point3 pos, short heading, AnimationState *a, int which, Point3 *at, Point3 *dir, float speed);
void floorAdd(Point3 pos, short heading, float size, int a, int b);
void P_AddParticle(ParticleDef *def, Point3 *at, Point3 *vel, float life);
int soundPlaySequence(AnimationHeader *h, GameObject *at, float volume);

class Seat : public GameObject {                        // what a player sits on (Player::vehicle)
public:
    virtual void getSeat(int slot, Point3 *at, short *heading);     // 0x88
};

// FAKEMATCH: min.s through inline assembly, once (0x19D518: the value first, 1.0 second, as the arguments stand); with a minimum in C++ (?:, if, <?)
// a comparison and a branch stand there instead.
static inline float minF(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a < b ? a : b;
#else
    asm("min.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}

// Seconds as frames: a function, as retail builds the tables of the state 1 in code (0x19B6F0-0x19BBE0), which macros or plain numbers do not give.
inline int frames(float seconds) { return (int)(seconds * 60.0f); }

// An attribute of an item by its type: its value, 0 when the item does not have it.
inline int attributeValue(item::description *d, int type)
{
    for (int i = 0; i < 4; i++) {
        if (d->attributes[i].type == type)
            return d->attributes[i].value;
    }
    return 0;
}

inline float distance(const Point3 &a, const Point3 &b)
{
    float x = a.x - b.x;
    float y = a.y - b.y;
    float z = a.z - b.z;
    return sqrtf(x * x + y * y + z * z);
}

inline float length(const Point3 &a) { return sqrtf(a.x * a.x + a.y * a.y + a.z * a.z); }

inline float flatDistance(const Point3 &a, const Point3 &b)
{
    float x = a.x - b.x;
    float y = a.y - b.y;
    return sqrtf(x * x + y * y);
}

inline void normalize(Point3 *v)
{
    float k = 1.0f / sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);
    v->x *= k;
    v->y *= k;
    v->z *= k;
}

inline void setRadius(Light *l, float r)
{
    l->radius = r;
    l->worldRadius = r;
    l->intensity = 1.0f / (r * r);
    l->worldDirZ = 1.0f / (r * r);
}

inline void setColor(Light *l, int r, int g, int b, int a)
{
    l->worldCol[0] = r;
    l->worldCol[1] = g;
    l->worldCol[2] = b;
    l->worldCol[3] = a;
    l->colR = r;
    l->colG = g;
    l->colB = b;
    l->colA = a;
}

// The next random number that the players do not share, 0 to 65535.
inline int asyncRand()
{
    asyncRandState = asyncRandState * 0x19660D + 0x3C6EF35F;
    return asyncRandState >> 16;
}

// A number below `n` by the shared chance.
inline int syncRandBelow(int n)
{
    syncRandState = syncRandState * 0x19660D + 0x3C6EF35F;
    return (syncRandState >> 16) % n;
}

// A direction by the shared chance: a point of the unit ball.
inline Point3 syncRandomInBall()
{
    float x, y, z;
    do {
        x = syncRand() * (1.0f / 65536.0f) * 2.0f - 1.0f;
        y = syncRand() * (1.0f / 65536.0f) * 2.0f - 1.0f;
        z = syncRand() * (1.0f / 65536.0f) * 2.0f - 1.0f;
    } while (x * x + y * y + z * z > 1.0f);
    Point3 v;
    v.z = z;
    v.y = y;
    v.x = x;
    return v;
}

// The quick spell of a player that was asked for last.
inline PlayerGold::SkillSlot *chosenSpell(int slot)
{
    PlayerGold::SkillSlot *s;
    if (player[slot].spellHand == 0)
        s = &player[slot].skillSlots[player[slot].quickSpell[0]];
    else if (player[slot].spellHand == 1)
        s = &player[slot].skillSlots[player[slot].quickSpell[1]];
    else
        s = 0;
    return s;
}

// The same, 0 when there is no spell in it.
inline PlayerGold::SkillSlot *chosenRealSpell(int slot)
{
    PlayerGold::SkillSlot *s;
    if (player[slot].spellHand == 0)
        s = &player[slot].skillSlots[player[slot].quickSpell[0]];
    else if (player[slot].spellHand == 1)
        s = &player[slot].skillSlots[player[slot].quickSpell[1]];
    else
        s = 0;
    if (s->skill == -1)
        s = 0;
    return s;
}

// castNewStyle stands in front of msg_run, as in retail (0x196C50, 0x197878): without its definition one branch before the call of it comes out
// as bnel instead of bne (0x199514).
// Casts a skill of the player's list: when the skill can be used, the spell is made at the middle of the weapon, turned to the
// nearest enemy in front of the player (or straight ahead), and the energy it costs is taken.
void Player::castNewStyle(spellStruct *spell)
{
    if (castDelay > 0 || !spell || strcmp(spell->name, "newstyle"))
        return;
    Skill *skill = skills[spell->skill];
    if (!(skill->flags & 1) && (flags & 0x20000))
        return;
    if (!skill->canCast(this))
        return;
    Point3 mid;
    Point3 a;
    Point3 b;
    modelGetCharAttachmentPos(modelHeader, pos, heading, &animation, 0, &a, 0, 1.0f);
    modelGetCharAttachmentPos(modelHeader, pos, heading, &animation, 1, &b, 0, 1.0f);
    mid.x = (a.x + b.x) * 0.5f;
    mid.y = (a.y + b.y) * 0.5f;
    mid.z = (a.z + b.z) * 0.5f;
    ListHead list;
    ListHead *out = &list;
    out->first = 0;
    objectGetSortedCreatureList(pos, heading, 340.0f, 20.0f, out, 0);
    Creature *target = 0;
    for (__listNode *n = list.first; n; n = n->next) {
        if (isEnemy((GameObject *)n->object)) {
            target = (Creature *)n->object;
            break;
        }
    }
    short ang = target ? 0x41C2 - iatan2(target->pos.x - pos.x, target->pos.y - pos.y) : heading;
    Spell *s = skill->cast(getSkillRank(spell->skill), this, mid, ang);
    if (s) {
        if (flags & 0x20000) {
            delete s;
        } else {
            addSpell(s);
            if (skill->kind == 1)
                listOnewayLink(&castSpell, &s->list04, s);
        }
    }
    castDelay = skill->maxRank;
    player[slot].energy.current -= skill->getEnergyCost(getSkillRank(spell->skill));
}

// Runs a player for a frame.
void Player::msg_run()
{
    struct pad *p;
    if ((levelFlags & 0x100) && !((frameNm ^ frameSlot) & 0xE0) && (unsigned short)(eRand() & 1) == 0) {
        Point3 at = pos + randomPoint(this) * 2.0f;
        at.z += height + (float)(int)eRand() * (1.0f / 65536.0f) * 12.0f;
        addEffect(17, at);
    }
    everyFrame(modelHeader);
    slideBack(1.0f);
    PlayerGold *g = &player[slot];
    hitPoints = g->hp;
    if (nmPlayersAlive == 2)
        setRadius(&light4B8, gamePlayerLightAttenuate * 240.0f * 0.66f);
    else
        setRadius(&light4B8, gamePlayerLightAttenuate * 240.0f);
    *(Point3 *)&light4B8.x = pos;
    light4B8.z += 64.0f;
    lightUpdatePosition(&light4B8);
    lightDeactivate(&light4F4);
    if (riseTime) {
        riseTime--;
        if (riseTime < 20)
            flags &= ~2;
    }
    if (g->hp > 0.0f) {
        if (!netGetCameraCustomControl(slot) && !cutMode && !gameIsPaused() && !pad[slot].buttons) {
            if (++idleFrames > idleLimit) {
                playerPlaySound(slot, 1);
                idleFrames = 0;
                idleLimit = (syncRandBelow(30) + slot * 45) * 60 + 3600;
            }
        } else {
            idleFrames = 0;
        }
    }
    if (castDelay > 0)
        castDelay--;
    if (g->hp > 0.0f && g->hp / g->hpv.maxHp < 0.4f) {
        int beat = frameNm & 0x3F;
        if (beat == 0)
            padBigRumble(slot, 0.12f, 1.0f);
        if (beat == 20)
            padBigRumble(slot, 0.09f, 1.0f);
    }
    if (processing) {
        switch (action) {
        case 0:
            playerAdvanceAnimation(1.0f);
            break;
        case 1:
            if (playerAdvanceAnimation(1.0f) & 1)
                footFallSound();
            smartWander();
            break;
        }
        return;
    }
    playerPlayRandomIdle();
    f4B4 = 1.0f;
    if (!hidden && !(flags & 8))
        playerDrawWeaponEffects(1.0f);
    if ((gameControlPaused && !netNetworkMode) || DLG_Active() || riseTime || recallOn || netGetCameraCustomControl(slot) ||
        engineTaskActive("jumpgate") || !netPlayerIsConnected(slot) || (flags & 0x400000) || hudNetWaiting)
        p = &zeroPad_007CC570;
    else
        p = &pad[slot];
    if (DLG_Active() && player[slot].hp > 0.0f)
        heading = lerpShortRot(heading, DLG_GetPlayerYaw(&pos), 0.125f, -1.0f, -1.0f);
    if (p->buttons == 0x416 && !cheatOn) {
        playerPlaySound(slot, 8);
        cheatOn = 1;
        for (int i = 0; i < nmPlayers; i++) {
            player[i].gold = 75000;
            player[i].takenLevel = 20;
            player[i].level = 20;
            player[i].attack = 200;
            player[i].hp = 5000.0f;
            player[i].hpv.maxHp = 5000.0f;
            player[i].energy.current = 5000.0f;
            player[i].energy.max = 5000.0f;
            player[i].experience = experienceTable[19];
            player[i].skillPoints = 999;
        }
    }
    lightIntensity[slot] += lightInc[slot];
    if (lightIntensity[slot] > 1.0f)
        lightIntensity[slot] = 1.0f;
    if (lightIntensity[slot] < 0.0f)
        lightIntensity[slot] = 0.0f;
    spellAlpha[slot] += spellAlphaInc[slot] * 3;
    if (spellAlpha[slot] > 80)
        spellAlpha[slot] = 80;
    if (spellAlpha[slot] < 0)
        spellAlpha[slot] = 0;
    walkVel.y = walkVel.x = 0.0f;
    item::description *weapon = g->weaponSets[g->weaponSet];
    if (weapon) {
        if (weapon->entry->weaponKind == 4)
            attackDelay = 0.33f;
        else
            attackDelay = 0.15f;
        if (weapon->entry->weaponKind == 4) {
            if (attackDelay < 0.0f)
                attackDelay = 0.0f;
        }
    } else {
        attackDelay = 0.33f;
    }
    if (player[slot].hp > 0.0f) {
        if (p->pressed & healthPotionButton[slot])
            drinkPotion(0, 0, 0, -1);
        if (p->pressed & energyPotionButton[slot])
            drinkPotion(1, 0, 0, -1);
    }
    if ((float)(frameNm - f46C) > 26.999999f) {
        f46C = 0;
        f46B = 0;
    }
    if (!(flags & 0x20000)) {
        if (g->spellButtons && g->spellButtons != spellButton1[slot] && g->spellButtons != spellButton2[slot])
            g->spellButtons = 0;
        if (action != PLAYER_SPECIAL_ATTACK) {
            if (p->pressed & spellButton1[slot]) {
                g->spellButtons = spellButton1[slot];
                g->spellHand = 0;
            } else if (p->pressed & spellButton2[slot]) {
                g->spellButtons = spellButton2[slot];
                g->spellHand = 1;
            }
        }
    }
    if (g->charClass == 0 && timers[2] && action != PLAYER_WAR_CRY) {
        g->energy.current -= g->energy.max * 0.0016666666f;
        if (g->energy.current <= 0.0f) {
            g->energy.current = 0.0f;
            timers[2] = 0;
        }
    }
    if (!(flags & 8)) {
        playerRegenerateHealth();
        playerRegenerateEnergy();
        playerProcessEffectTimers();
        if (gameDeathHeight > -90000.0f && pos.z < gameDeathHeight) {
            if (!cheatInvulnerability)
                flags |= 2;
            hurtFlags = 0;
            damageTaken = 1000000.0f;
        }
        playerDamageHandler();
        if (!gamePause && !gameControlPaused && !DLG_Active() && !netGetCameraCustomControl(slot) && !(flags & 0x20000)) {
            playerNewQuickToggle(p);
            playerItemScan(p, 0);
        }
    }
    int held = 0;               // the button that holds the shield spell
    if (!(p->buttons & 0xF000) && !castDelay) {
        for (int i = 0; i < 2; i++) {
            if ((i == 0 && (p->pressed & spellButton1[slot])) || (i && (p->pressed & spellButton2[slot]))) {
                PlayerGold::SkillSlot *s = &player[slot].skillSlots[player[slot].quickSpell[i]];
                if (s && s->kind == 7) {
                    if (strcmp(s->name, "newstyle"))
                        break;
                    Skill *k = skills[s->skill];
                    float cost = k->getEnergyCost(getSkillRank(s->skill));
                    if (player[slot].energy.current >= cost)
                        held = i == 0 ? spellButton1[slot] : spellButton2[slot];
                    else
                        playerPlaySound(slot, 4);
                    break;
                }
            }
        }
    }
    wantsBlock = 0;
    if ((p->buttons & blockButton[slot]) && !(levelFlags & 0x10000000) && playerCanBlock(slot, action))
        wantsBlock = 1;
    switch (action) {
    case PLAYER_SITTING:
        if ((flags & 0x20000) && (p->pressed & 0x10)) {
            action = PLAYER_IDLE;
            break;
        }
        playerAdvanceAnimation(1.0f);
        ((Seat *)vehicle)->getSeat(slot, &pos, &heading);
        objectUpdateInGrid(this);
        if (!playerIsAnimPlaying("nw_seated.anm") && strcmp(levelName + 0x51, "bronzeht")) {
            if (lumpFindResource(resources->id, "nw_seated.anm"))
                animAddTransitionTo(&animation, (AnimationHeader *)lumpFindResource(resources->id, "nw_seated.anm"), 0.1f, 3);
            else
                animAddTransitionTo(&animation, (AnimationHeader *)lumpFindResource(resources->id, "nw_idlea.anm"), 0.1f, 3);
        }
        break;
    case 7:                     // a leap
        if (animation.slots[animation.count - 1].position >= 4.0199996f || inAir) {
            if (!tookOff) {
                if (quiet)
                    worldPerturbWater(world, pos - Point3(0.0f, 0.0f, 32.0f), 3000.0f, 24.0f);
                playerPlaySound(slot, 13);
                tookOff = 1;
                speedZ = 360.0f;
                pos.z += 0.02f;
            }
            inAir = 1;
        }
        if (speedZ > 0.0f)
            speedZ -= 13.499999f;
        playerMove(0, p, 0);
        break;
    case PLAYER_BLOCKING: {
        int start = 0;
        int group = player[slot].animSet * 13;
        if (!playerIsAnimPlaying(resources[group + 20].id))
            start = !playerIsAnimPlaying(resources[group + 16].id);
        playerAdvanceAnimation(1.0f);
        if (!playerIsAnimPlaying(resources[group + 19].id))
            animAddTransitionTo(&animation, (AnimationHeader *)resources[player[slot].animSet * 13 + 19].anim, 0.1f, 0x2801);
        if (p->buttons & blockButton[slot]) {
            if (!canEvade || start) {
                canEvade = 1;
                animAddTransitionTo(&animation, (AnimationHeader *)resources[player[slot].animSet * 13 + 16].anim, 0.1f, 0x803);
                action = PLAYER_BLOCKING;
            }
            g->blockTime -= 0.016666666f;
        } else {
            g->blockTime = 0.0f;
            canEvade = 0;
            action = PLAYER_IDLE;
            wantsBlock = 0;
            animation.slots[animation.count - 1].weightOutStep = -0.08333333f;
            animation.slots[animation.count - 2].weightOutStep = -0.08333333f;
        }
        if (playerGetSkillRank(slot, 59) > 0) {
            Point3 mid, left, right;
            modelGetCharAttachmentPos(modelHeader, pos, heading, &animation, 0, &left, 0, 1.0f);
            modelGetCharAttachmentPos(modelHeader, pos, heading, &animation, 1, &right, 0, 1.0f);
            mid.x = (left.x + right.x) * 0.5f;
            mid.y = (left.y + right.y) * 0.5f;
            mid.z = (left.z + right.z) * 0.5f;
            Point3 vel = syncRandomInBall() * 10.0f;
            static ParticleDef oniSuckParticle(243, 17, 240, 234, 229, 27, 220, 119, 22.718f, 9.616f, 0.0f, 1, 2, 9, 0);
            P_AddParticle(&oniSuckParticle, &mid, &vel, 0.0f);
        }
        playerMove(1, p, 0);
        playerEvadeHandler(p);
        break;
    }
    case PLAYER_EVADING:
        playerAdvanceAnimation(1.0f);
        if (!(animation.status & 8)) {
            if (!(p->buttons & blockButton[slot])) {
                action = PLAYER_IDLE;
                animation.slots[animation.count - 1].weightOutStep = -0.08333333f;
                animation.slots[animation.count - 2].weightOutStep = -0.08333333f;
                canEvade = 0;
            } else {
                canEvade = 1;
                action = PLAYER_BLOCKING;
            }
        }
        playerMove(1, p, 0);
        break;
    case PLAYER_WAR_CRY:
        playerAdvanceAnimation(1.0f);
        if (glowFrame == frameNm - 30)
            new (blockAlloc(sizeof(LightEffect))) LightEffect(pos + Point3(0.0f, 0.0f, 36.0f), 255.0f, 155.0f, 0.0f, -96.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                                              180.0f, 144.0f, 0.0f, 5.0f, this, 0);
        if (!(animation.status & 0x20)) {
            glowFrame = frameNm;
            action = PLAYER_IDLE;
            animation.slots[animation.count - 1].weightOut = 1.0f;
            animation.slots[animation.count - 1].weightOutStep = -0.08333333f;
        }
        break;
    case PLAYER_GROUND_POUND: {
        int events = playerAdvanceAnimation(1.0f);
        if (events & 1) {
            playerPlaySound(slot, 10);
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_bw_pound.anm"), player[slot].creature, 1.0f);
        }
        if (flags & 0x20000)
            break;
        if (events & 7) {
            Point3 at(0.0f, 0.0f, 0.0f);
            int side = 0;
            if (events & 1)
                side = -0x4000;
            else if (events & 2)
                side = 0;
            else if (events & 4)
                side = 0x4000;
            at.x = pos.x + icos(heading + side) * 24.0f;
            at.y = pos.y + isin(heading + side) * 24.0f;
            at.z = pos.z + 60.0f;
            objectRadialDamage(this, at, 1, 0.0f, 48.0f, 0x40000, 64, 1);
        }
        if (events & 8)
            new (blockAlloc(sizeof(GroundPoundEffect))) GroundPoundEffect(pos, heading, (Skill *)skills[38], playerGetSkillRank(slot, 38), this);
        if (!(animation.status & 8)) {
            animation.slots[animation.count - 1].weightOut = 1.0f;
            actionFrame = frameNm;
            action = PLAYER_IDLE;
            animation.slots[animation.count - 1].weightOutStep = -0.08333333f;
        }
        break;
    }
    case PLAYER_CASTING:
        if (flags & 0x20000) {
            playerAdvanceAnimation(1.0f);
            if (flags & 0x20000)
                break;
        }
        if (p->pressed & player[slot].spellButtons) {
            PlayerGold::SkillSlot *s = chosenRealSpell(slot);
            if (s && s->skill == 49) {
                SpellBash *bash = (SpellBash *)checkIfSpellIsRunning(typeid(SpellBash));
                if (bash && bash->canQueue())
                    cutShort = 1;
            }
            if (s && s->skill == 34) {
                SpellShieldBash *bash = (SpellShieldBash *)checkIfSpellIsRunning(typeid(SpellShieldBash));
                if (bash && bash->canQueue())
                    cutShort = 1;
            }
        }
        break;
    case PLAYER_CHARGING:
        animation.slots[3].weightInStep = 0.1f;
        animation.slots[3].weightOut = 1.0f;
        animation.slots[3].weightOutStep = 0.0f;
        playerAdvanceAnimation(2.0f);
        playerMove(2, p, 0);
        break;
    case PLAYER_IDLE: {
        shotSpell = 0;
        if (groundTime) {
            PlayerGold *me = &player[slot];
            PlayerGold::SkillSlot *s = chosenSpell(slot);
            int cast = 0;
            if (s->kind == 2) {
                if ((p->pressed & player[slot].spellButtons) && animation.count >= 4) {
                    if (!(levelFlags & 0x10000000)) {
                        if (!castDelay)
                            cast = 1;
                    } else if (!castDelay) {
                        playerPlaySound(slot, 6);
                    }
                }
            } else if (((p->buttons & player[slot].spellButtons) || cutShort) && player[slot].energy.current > 1.0f) {
                if (!(levelFlags & 0x10000000)) {
                    if (castDelay)
                        return;
                    cast = 1;
                } else {
                    if (castDelay)
                        return;
                    playerPlaySound(slot, 6);
                }
            }
            if (!netNetworkMode && hudQuickSpellOn[slot])
                cast = 0;
            if (s->skill == -1)
                cast = 0;
            if (player[slot].blank.leaveVehicle)
                cast = 0;
            if (cast) {
                if (s->skill == 37) {
                    if (me->animSet == 4 || me->animSet == 6) {
                        cast = 0;
                        hudSetInfoMessage(textGetString("slam_warn"), 180, slot, 0);
                    }
                } else if (s->energyCost == 999.0f && player[slot].energy.current < player[slot].energy.max) {
                    cast = 0;
                }
            }
            cutShort = 0;
            if (cast && s->active) {
                float cost;
                if (!strcmp(s->name, "newstyle")) {
                    Skill *k = skills[s->skill];
                    cost = k->getEnergyCost(getSkillRank(s->skill));
                } else if (s->skill == 37)
                    cost = (float)(playerGetFeatRank(slot, 0x20000LL) - 1) * 3.999981f + 13.0f;
                else
                    cost = s->energyCost;
                if (player[slot].energy.current >= cost || cost == 999.0f) {
                    int other = 0;          // a spell that is cast in the state 5
                    if (!strcmp(s->name, "newstyle")) {
                        if (s->kind == 7)
                            castNewStyle((spellStruct *)s);
                        else if (s->kind == 8)
                            shotSpell = (spellStruct *)s;
                        else
                            other = 1;
                    } else if (s->skill == 14) {
                        char name[64];
                        if (player[slot].animSet == 0)
                            sprintf(name, "ohw_warcry.anm");
                        else if (player[slot].animSet == 5)
                            sprintf(name, "nw_warcry.anm");
                        else if (player[slot].animSet == 2)
                            sprintf(name, "dha_warcry.anm");
                        else if (player[slot].animSet == 1)
                            sprintf(name, "dhs_warcry.anm");
                        else if (player[slot].animSet == 3)
                            sprintf(name, "l_warcry.anm");
                        else if (player[slot].animSet == 7)
                            sprintf(name, "dw_warcry.anm");
                        if (!timers[2]) {
                            animAddOneShot(&animation, (AnimationHeader *)lumpFindResource(resources->id, name), 0.1f, 0.1f, 0x22);
                            timers[2] = 780;
                            action = PLAYER_WAR_CRY;
                            glowFrame = frameNm;
                            break;
                        }
                    } else if (s->skill == 37) {
                        if (!attackMode && animation.count < 6) {
                            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_bw_slam.anm"), this, 1.0f);
                            turnSpeed = 2.8f;
                            blowTime = 0.857f;
                            actionFrame = frameNm;
                            blowCount = 0;
                            walkBlend = 0.0f;
                            attackMode = 2;
                            me->energy.current -= cost;
                            for (int i = 1; i < animation.capacity; i++) {
                                animation.slots[i].weightIn = 0.0f;
                                animation.slots[i].weightOut = 0.0f;
                            }
                            animAddOneShot(&animation, (AnimationHeader *)resources[player[slot].animSet * 13 + 12].anim, 0.1f, 0.1f, 0x812);
                            if (!(flags & 0x20000))
                                new (blockAlloc(sizeof(LightEffect))) LightEffect(pos + Point3(0.0f, 0.0f, 44.0f), 255.0f, 103.0f, 115.0f, 0.0f, 0.0f, 0.0f,
                                                                                  0.0f, 0.0f, 120.0f, 60.0f, 0.5f, 1.187997f, 0, 0);
                            action = PLAYER_ATTACKING;
                        }
                    } else if (s->skill == 12) {
                        actionFrame = frameNm;
                        action = PLAYER_GROUND_POUND;
                        animAddOneShot(&animation, (AnimationHeader *)lumpFindResource(resources->id, "dha_quake.anm"), 0.1f, 0.1f, 0xA);
                    } else if (s->skill == 4 || s->skill == 5 || s->skill == 6 || s->skill == 19 || s->skill == 18) {
                        PlayerGold *q = &player[slot];
                        if (q->animSet != 4 && q->weaponSets[1])
                            q->weaponSet = 1;
                        if (player[slot].animSet == 4) {
                            if (player[slot].equipped[8]) {
                                attackMode = 1;
                                if (s->skill == 4)
                                    shotKind = 1;
                                else if (s->skill == 5)
                                    shotKind = 2;
                                else if (s->skill == 6)
                                    shotKind = 3;
                                else if (s->skill == 19)
                                    shotKind = 5;
                                else if (s->skill == 18)
                                    shotKind = 6;
                            } else if (!(flags & 0x20000)) {
                                for (int i = 0; i < 64; i++)
                                    ;
                            }
                            if (player[slot].equipped[8] && (unsigned int)((unsigned short)player[slot].equipped[8]->quantity - 1) < 20) {
                                fadeTimer[slot][6] = 240;
                                fadeIconY[slot][6] = hudGetFadeIconPos(slot, 6);
                            }
                            if (!(flags & 0x20000) && !player[slot].equipped[8]) {
                                playerPlaySound(slot, 5);
                                fadeTimer[slot][3] = 120;
                                fadeIconY[slot][3] = hudGetFadeIconPos(slot, 3);
                            }
                        }
                        castDelay = s->cooldown;
                    } else {
                        other = 1;
                    }
                    if (other) {
                        castDelay = s->cooldown;
                        playerPlaySound(slot, 11);
                        action = PLAYER_SPECIAL_ATTACK;
                        actionFrame = frameNm;
                        break;
                    }
                } else {
                    playerPlaySound(slot, 4);
                }
            }
        }
        int button = attackButton[slot];
        if (shotKind || shotSpell)
            button = player[slot].spellButtons;
        if (!(p->buttons & player[slot].spellButtons))
            shotKind = 0;
        if ((levelFlags & 0x10000000) && ((p->buttons & button) || (p->pressed & blockButton[slot])))
            playerPlaySound(slot, 6);
        if (!(levelFlags & 0x10000000) && (p->buttons & (button | held))) {
            if ((g->charClass == 0 || g->charClass == 2 || g->charClass == 3) && (player[slot].animSet == 4 || player[slot].animSet == 6)) {
                int empty = 1;
                if (g->equipped[8])
                    empty = g->equipped[8]->quantity < 1;
                if ((float)(int)eRand() * (1.0f / 65536.0f) <= 0.1f || empty) {
                    Point3 at(0.0f, 0.0f, 0.0f);
                    playerFindTarget(72.0f);
                    if (enemies.first) {
                        GameObject *o = firstEnemy();
                        turnToFace(0, o->pos);
                        at = firstEnemy()->pos;
                        if (!playerIsAnimPlaying("b_attackb.anm") && !playerIsAnimPlaying("nw_atakseq3.anm")) {
                            actionFrame = frameNm;
                            if (distance(at, pos) < 60.0f) {
                                action = PLAYER_ATTACKING;
                                if (g->animSet == 4) {
                                    animAddOneShot(&animation, (AnimationHeader *)lumpFindResource(resources->id, "b_attackb.anm"), 0.1f, 0.1f, 0x802);
                                    blowTime = 0.9f;
                                } else if (g->animSet == 6) {
                                    animAddOneShot(&animation, (AnimationHeader *)lumpFindResource(resources->id, "nw_atakseq3.anm"), 0.1f, 0.1f, 0x802);
                                }
                                break;
                            }
                        }
                    }
                }
            }
            if (player[slot].animSet == 6) {
                if (p->buttons & button) {
                    action = PLAYER_SHOOTING;
                    shotKind = 7;
                }
            } else if (player[slot].animSet == 4) {
                if (attackMode || (p->buttons & (button | held))) {
                    attackMode = 0;
                    if (player[slot].equipped[8]) {
                        playerDrawTargettingLine(slot);
                        if (padGetAnalogButton(p, attackButton[slot]) < 0.13f && padGetAnalogButton(p, player[slot].spellButtons) < 0.13f) {
                            for (int i = 1; i < animation.capacity; i++)
                                animation.slots[i].weightOutStep = -0.11666666f;
                            playerMove(1, p, 0);
                            playerAdvanceAnimation(1.0f);
                            break;
                        }
                        if (p->buttons & attackButton[slot])
                            shotKind = 0;
                        action = PLAYER_SHOOTING;
                    } else if (!(flags & 0x20000)) {
                        for (int i = 0; i < 64; i++) {
                            if (player[slot].pages[0].slots[i].entry && player[slot].pages[0].slots[i].entry->armorKind == 8)
                                player[slot].equipped[8] = &player[slot].pages[0].slots[i];
                        }
                    }
                    if (!(flags & 0x20000)) {
                        if (player[slot].equipped[8] && (unsigned int)((unsigned short)player[slot].equipped[8]->quantity - 1) < 20) {
                            fadeTimer[slot][6] = 240;
                            fadeIconY[slot][6] = hudGetFadeIconPos(slot, 6);
                        }
                        if (!player[slot].equipped[8]) {
                            playerPlaySound(slot, 5);
                            fadeTimer[slot][3] = 120;
                            fadeIconY[slot][3] = hudGetFadeIconPos(slot, 3);
                        }
                    }
                }
            } else if ((float)(frameNm - actionFrame) >= attackDelay * 60.0f && (attackMode || ((p->pressed & attackButton[slot]) | held))) {
                action = PLAYER_ATTACKING;
            }
            if (action == PLAYER_SHOOTING || action == PLAYER_ATTACKING) {
                actionFrame = frameNm;
                blowTime = 1.6f;
                lastAttackAnim = 1;
                attackMode = 0;
                blowCount = 0;
                walkBlend = 0.0f;
                for (int i = 1; i < animation.capacity; i++) {
                    animation.slots[i].weightIn = 0.0f;
                    animation.slots[i].weightOut = 0.0f;
                }
                if (action == PLAYER_SHOOTING)
                    animAddOneShot(&animation, (AnimationHeader *)resources[player[slot].animSet * 13 + 14].anim, 0.1f, 0.1f, 0x12);
                else
                    animAddOneShot(&animation, (AnimationHeader *)resources[player[slot].animSet * 13 + 14].anim, 0.1f, 0.1f, 0x802);
                break;
            }
        } else if (wantsBlock == 1 || ((p->buttons & blockButton[slot]) && !(levelFlags & 0x10000000))) {
            if (playerCanBlock(slot, action))
                action = PLAYER_BLOCKING;
            else
                hudSetInfoMessage(textGetString("ErrorBlocking"), 180, slot, 0);
        }
        playerEvadeHandler(p);
        g->blockTime += 0.016666666f;
        if (g->blockTime >= 0.25f)
            g->blockTime = 0.5f;
        int steps = playerMove(0, p, 0);
        if (steps & 4)
            footFallSound();
        else if (steps & 1)
            footFallSound();
        break;
    }
    case PLAYER_SHOOTING: {
        playerDrawTargettingLine(slot);
        int when = 22;
        if (shotKind == 7)
            when = 17;
        item::description *weapon = g->weaponSets[g->weaponSet];
        float speed = 1.0f;
        if (netNetworkMode)
            when /= 2;
        float faster = 0.0f;
        if (weapon)
            faster += (float)attributeValue(weapon, 20) * 0.09f;
        speed += faster;
        playerAdvanceAnimation(speed);
        if (slowPct > 0 && slowPct <= 60)
            speed *= (float)(60 - slowPct) * 0.016666666f;
        when = (int)((float)when / speed);
        if (shotKind == 7 && weapon) {
            float force = 500.0f;
            if (weapon->flags & 0x1000000)
                force = 350.0f;
            Point3 target(0.0f, 0.0f, 0.0f);
            playerFindTarget(300.0f);
            if (enemies.first) {
                GameObject *o = firstEnemy();
                turnToFace(0, o->pos);
                target = firstEnemy()->pos;
                if (playerGetFeatRank(slot, 0x200000LL)) {
                    Creature *c = (Creature *)firstEnemy();
                    float t = flatDistance(c->pos, pos) / force;
                    target.x += c->vel2.x * t;
                    target.y += c->vel2.y * t;
                }
            }
            if (frameNm - actionFrame == when && !(flags & 0x20000)) {
                Point3 hand, front;
                released = 1;
                modelGetCharAttachmentPos(modelHeader, pos, heading, &animation, 0, &hand, &front, 1.0f);
                short angle = heading + (int)((unsigned int)syncRand() % 2600) - 1300;
                if (enemies.first)
                    angle = 0x4000 - iatan2(target.x - hand.x, target.y - hand.y);
                Point3 dir(icos(angle) * force, isin(angle) * force, (float)syncRandBelow(40) + 40.0f);
                if (enemies.first)
                    dir.z = distance(pos, target) - 120.0f;
                item::description *held2 = player[slot].equipped[2];
                _modelHeader *model = (_modelHeader *)item::globalItem[item::getProxyMeshId(held2)].resource0;
                _texture *tex = (_texture *)item::globalItem[item::getProxyMeshId(held2)].resource1;
                int low, high;
                item::getDamageRange(weapon, &low, &high);
                if (weapon->flags & 0x1000000) {
                    if (strstr("firepotion", weapon->entry->name))
                        new (blockAlloc(sizeof(playerProjectile)))
                            playerProjectile(model, tex, hand, dir, angle - 0x4000, this, 0, 0, low, high, 0, 0, statC, 1, 0);
                    else if (strstr("gaspotion", weapon->entry->name))
                        new (blockAlloc(sizeof(playerProjectile)))
                            playerProjectile(model, tex, hand, dir, angle - 0x4000, this, 0, 0, low, high, 0, 0, statC, 2, 0);
                    else if (strstr("explodingpotion", weapon->entry->name))
                        new (blockAlloc(sizeof(playerProjectile)))
                            playerProjectile(model, tex, hand, dir, angle - 0x4000, this, 0, 0, low, high, 0, 0, statC, 3, 0);
                } else {
                    new (blockAlloc(sizeof(playerProjectile)))
                        playerProjectile(model, tex, hand, dir, angle + 0x4000, this, 0, 0, low, high, 0, 0, statC + 100, 0, weapon);
                }
                if (!(flags & 0x20000))
                    held2->quantity--;
                if (held2->quantity <= 0) {
                    for (int i = 0; i < 64; i++) {
                        if (&player[slot].pages[0].slots[i] == player[slot].equipped[2])
                            removeItemFromInventory(slot, i, 0, 0);
                    }
                }
            }
        } else if (frameNm - actionFrame == when) {
            if (player[slot].equipped[8]) {
                Point3 from(pos.x, pos.y, pos.z + 48.0f);
                Point3 hand;
                modelGetCharAttachmentPos(modelHeader, pos, heading, &animation, 0, &hand, 0, 1.0f);
                from = hand;
                Point3 target(0.0f, 0.0f, 0.0f);
                playerFindTarget(300.0f);
                if (enemies.first) {
                    GameObject *o = firstEnemy();
                    turnToFace(0, o->pos);
                    target = firstEnemy()->pos;
                    if (playerGetFeatRank(slot, 0x200000LL)) {
                        Creature *c = (Creature *)firstEnemy();
                        float t = flatDistance(c->pos, pos) * 0.25f * 100.0f;
                        target.x += c->vel2.x * t;
                        target.y += c->vel2.y * t;
                    }
                }
                ListHead list;
                int aim = heading;
                short straight = heading;
                aim += syncRandBelow(500) - 250;
                objectGetSortedCreatureList(pos, straight, 340.0f, 20.0f, &list, 0);
                Creature *enemy = 0;
                for (ListNode *l = list.first; l; l = l->next) {
                    if (isEnemy((GameObject *)l->object)) {
                        enemy = (Creature *)l->object;
                        break;
                    }
                }
                short angle;
                if (enemy)
                    angle = 0x4000 - iatan2(enemy->pos.x - pos.x, enemy->pos.y - pos.y) + (int)((unsigned int)syncRand() % 500) + 200;
                else
                    angle = heading + syncRandBelow(500) - 250;
                Point3 dir(icos(angle) * 10.0f * 100.0f, isin(angle) * 10.0f * 100.0f, (float)(syncRandBelow(60) - 30));
                if (enemy) {
                    Point3 to = enemy->pos;
                    to.z += enemy->height * 0.5f;
                    dir = to - from;
                    normalize(&dir);
                    dir.x = icos(angle);
                    dir.y = isin(angle);
                    dir *= 1000.0f;
                    dir.z += (float)(syncRandBelow(60) - 30);
                    if (dir.z < -300.0f)
                        dir.z = -300.0f;
                    else if (dir.z > 300.0f)
                        dir.z = 300.0f;
                }
                if (!(flags & 0x20000) && enemy && (enemy->flags & 0x20))
                    enemy->msg_alert(2, 0.0f, pos, this);
                PlayerGold::SkillSlot *s = chosenSpell(slot);
                int skill = s->skill;
                if (skill == -1)
                    shotSpell = 0;
                int left = player[slot].equipped[8]->quantity;
                if (shotSpell && skill == 46) {
                    Skill *k = skills[46];
                    int used = k->evaluateRampAtRank(2, playerGetSkillRank(slot, 46));
                    if (!(flags & 0x20000))
                        left -= used;
                } else if (!(flags & 0x20000)) {
                    left--;
                }
                if (left < 0)
                    left = 0;
                PlayerGold *me = &player[slot];
                item::description *bow = me->weaponSets[me->weaponSet];
                if (bow) {
                    int attack = item::getAttackBonus(bow);
                    int bowFlags = (int)bow->flags;
                    scriptStart("*arrowShootNotify");
                    char name[64];
                    sprintf(name, "swsh_arrow%d.anm", syncRandBelow(5) + 1);
                    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
                    if (shotSpell) {
                        castNewStyle(shotSpell);
                        castDelay = 0;
                    } else {
                        int least = me->damageMin;
                        int most = me->damageMax;
                        if (shotKind) {
                            least = s->damageMin;
                            most = s->damageMax;
                        }
                        if (shotKind != 3) {
                            int kinds = bow->entry->flags;
                            if (shotKind)
                                kinds &= ~4;
                            if (!(flags & 0x20000))
                                new (blockAlloc(sizeof(MissileWeapon))) MissileWeapon(shotKind, (_modelHeader *)item::globalItem[0].resource0,
                                     (_texture *)item::globalItem[0].resource1, from, dir, aim - 0x4000, this, 0, 0,
                                     least, most, attack, bowFlags,
                                     me->attack, kinds, bow);
                        }
                        if (shotKind == 3) {
                            int low, high;
                            item::getDamageRange(bow, &low, &high);
                            int shots = 1;
                            int more = shots - 1;
                            if (player[slot].equipped[8]->quantity < shots)
                                more = player[slot].equipped[8]->quantity - 1;
                            if (more == 0) {
                                if (!(flags & 0x20000))
                                    new (blockAlloc(sizeof(MissileWeapon))) MissileWeapon(shotKind, (_modelHeader *)item::globalItem[0].resource0,
                                         (_texture *)item::globalItem[0].resource1, from, dir, aim - 0x4000, this, 0, 0,
                                         low, high, attack, bowFlags,
                                         me->attack + ((Player *)me->creature)->abilityBonus[2], bow->entry->flags, bow);
                            } else {
                                int fan = more * 2048;
                                int at = -fan / 2;
                                for (int i = 0; i < more + 1; i++) {
                                    int yaw = aim + at;
                                    dir.x = icos(yaw) * 4.0f * 100.0f;
                                    dir.y = isin(yaw) * 4.0f * 100.0f;
                                    if (!(flags & 0x20000))
                                        new (blockAlloc(sizeof(MissileWeapon))) MissileWeapon(shotKind, (_modelHeader *)item::globalItem[0].resource0,
                                             (_texture *)item::globalItem[0].resource1, from, dir, yaw - 0x4000, this, 0, 0,
                                             low, high, attack, bowFlags,
                                             me->attack + ((Player *)me->creature)->abilityBonus[2], bow->entry->flags, bow);
                                    at += fan / more;
                                }
                            }
                            me->energy.current -= s->energyCost;
                        } else if (shotKind == 1 || shotKind == 2 || shotKind == 5 || shotKind == 6) {
                            me->energy.current -= s->energyCost;
                        }
                        shotKind = 0;
                    }
                    if (!(flags & 0x20000)) {
                        if (left == 0) {
                            for (int i = 0; i < 64; i++) {
                                if (&player[slot].pages[0].slots[i] == player[slot].equipped[8]) {
                                    removeItemFromInventory(slot, i, 0, 0);
                                    break;
                                }
                            }
                            player[slot].equipped[8] = 0;
                        } else {
                            player[slot].equipped[8]->quantity = left;
                        }
                    }
                }
            }
        }
        playerRecomputeWeight(slot);
        if ((p->pressed & attackButton[slot]) && frameNm - actionFrame >= 15)
            attackMode = 1;
        if (netNetworkMode)
            playerMove(6, p, 0);
        else
            playerMove(1, p, 0);
        if (!(animation.status & 0x10)) {
            released = 0;
            if ((float)(frameNm - actionFrame) >= attackDelay * 60.0f)
                action = PLAYER_IDLE;
        }
        break;
    }
    case PLAYER_ATTACKING: {
        PlayerGold *me = &player[slot];
        // Per weapon style: when the swings of the attack are played (in seconds), and the frames in which they hit. What retail shows is the
        // frames; the seconds in frames() are the roundest that give them.
        float times[9] = {0.333f, 0.667f, 1.267f, 1.767f, 2.4f, 2.8f, 3.4f};
        int hits[11] = {0, frames(0.27f), frames(0.57f), frames(1.17f), frames(1.57f), frames(2.22f), frames(2.59f), frames(3.22f), 999, 999};
        int swings = 7;
        float speed = 1.0f;
        float twoTimes[9] = {0.32f, 0.667f, 1.45f, 1.8f, 2.3f, 2.8f, 3.4f};
        int twoHits[11] = {0, frames(0.22f), frames(0.59f), frames(1.12f), frames(1.59f), frames(2.17f), frames(2.62f), frames(3.32f), 999, 999};
        float fistTimes[2] = {0.23f, 0.55f};
        int fistHits[4] = {0, frames(0.27f), frames(0.42f), 999};
        float axeTimes[4] = {0.5f, 1.1f, 1.65f, 2.45f};
        int axeHits[7] = {0, frames(0.44f), frames(1.01f), frames(1.56f), frames(2.12f), 999, 999};
        float swordTimes[8] = {0.333f, 0.667f, 1.267f, 1.767f, 2.4f, 2.8f, 3.4f};
        int swordHits[10] = {0, frames(0.27f), frames(0.57f), frames(1.17f), frames(1.57f), frames(2.22f), frames(2.59f), frames(3.22f), 999, 999};
        float spearTimes[9] = {0.333f, 1.0f, 1.7f, 1.9f, 2.4f, 2.9f, 3.6f, 4.1f, 4.5f};
        int spearHits[11] = {0, frames(0.27f), frames(0.97f), frames(1.59f), frames(1.82f), frames(2.27f), frames(2.77f), frames(3.42f), frames(3.92f), frames(4.37f), 999};
        float slamTimes[3] = {0.857f, 0.857f, 0.857f};
        int slamHits[3] = {0, frames(0.39f), 999};
        if (attackMode == 2) {
            glow.r2 = 142;
            glow.g2 = 58;
            glow.b2 = 82;
            glow.a = 64;
            glow.r = 142;
            glow.g = 58;
            glow.b = 82;
            glow.pad = 64;
            swings = 1;
            for (int i = 0; i < 3; i++)
                hits[i] = slamHits[i];
            for (int i = 0; i < 3; i++)
                times[i] = slamTimes[i];
        } else if (me->animSet == 2) {
            swings = 4;
            for (int i = 0; i < 6; i++)
                hits[i] = axeHits[i];
            for (int i = 0; i < 4; i++)
                times[i] = axeTimes[i];
        } else if (me->animSet == 1) {
            swings = 7;
            for (int i = 0; i < 9; i++)
                hits[i] = swordHits[i];
            for (int i = 0; i < 7; i++)
                times[i] = swordTimes[i];
        } else if (me->animSet == 3) {
            swings = 9;
            for (int i = 0; i < 11; i++)
                hits[i] = spearHits[i];
            for (int i = 0; i < 9; i++)
                times[i] = spearTimes[i];
        } else if (me->animSet == 5) {
            swings = 2;
            for (int i = 0; i < 4; i++)
                hits[i] = fistHits[i];
            for (int i = 0; i < 2; i++)
                times[i] = fistTimes[i];
        } else if (me->animSet == 7) {
            swings = 7;
            for (int i = 0; i < 11; i++)
                hits[i] = twoHits[i];
            for (int i = 0; i < 9; i++)
                times[i] = twoTimes[i];
        }
        item::description *weapon = me->weaponSets[me->weaponSet];
        int extra = 0;
        float faster = 0.0f;
        if (weapon) {
            float other = 0.0f;
            if (me->equipped[1])
                other = (float)attributeValue(me->equipped[1], 20) * 0.09f;
            float own = (float)attributeValue(weapon, 20) * 0.09f;
            if (own < other)
                own = other;
            faster += own;
        }
        if (me->animSet == 7)
            faster *= 0.5f;
        float aura = 0.0f;
        for (int i = 0; i < nmPlayersAlive; i++) {
            SpellAncestralCall *call = (SpellAncestralCall *)player[playersAlive[i]].creature->checkIfSpellIsRunning(typeid(SpellAncestralCall));
            if (call) {
                float amount;
                if (call->posInAura(&pos, 0, &amount) || call->caster == this) {
                    if (aura < amount)
                        aura = amount;
                }
            }
        }
        if (aura != 0.0f)
            speed *= aura;
        if (timers[2])
            faster += 0.25f;
        if (timers[4])
            faster += 0.1f;
        speed += faster;
        playerAdvanceAnimation(speed);
        if (slowPct > 0 && slowPct <= 60)
            speed *= (float)(60 - slowPct) * 0.016666666f;
        for (int i = 0; i < swings; i++)
            times[i] /= speed;
        for (int i = 0; i < swings + 2; i++)
            hits[i] = (int)((float)hits[i] / speed);
        if (frameNm - actionFrame == 1 || !enemies.first) {
            float reach = 48.0f;
            Point3 facing(icos(heading), isin(heading), 0.0f);
            if (me->animSet == 1 || me->animSet == 3)
                reach = 58.0f;
            Point3 lo(pos.x - reach, pos.y - reach, pos.z - 72.0f);
            Point3 hi(pos.x + reach, pos.y + reach, pos.z + 72.0f);
            GameObject *found[256];
            int best = -1;
            float bestScore = 1e+13f;
            objectFindInBox(lo, hi, found, 256);
            listDestroy(&sweepTargets);
            for (int i = 0; found[i]; i++) {
                GameObject *o = found[i];
                if (o == this)
                    continue;
                if (o->flags & 0x49)
                    continue;
                if (o->flags & 0x20) {
                    if (((Creature *)o)->charmTimer)
                        continue;
                    if (((Creature *)o)->flags64 & 0x4000000)
                        continue;
                }
                if (o->flags & 0x1000000)
                    continue;
                Point3 to(o->pos.x - pos.x, o->pos.y - pos.y, 0.0f);
                float away = length(to);
                Point3 dir = to * (1.0f / away);
                if (dot(dir, facing) < 0.0f)
                    continue;
                if (me->animSet == 2 && (signed char)blowCount == 3)
                    listOnewayLink(&sweepTargets, LINKS(o), o);
                float straight = dot(dir, facing);
                if (straight < 0.5f)
                    continue;
                float gap = away - o->radius;
                if (gap >= reach)
                    continue;
                float score = gap - straight * 32.0f;
                if (bestScore < score)
                    continue;
                best = i;
                bestScore = score;
            }
            listDestroy(&enemies);
            if (best != -1)
                listOnewayLink(&enemies, LINKS(found[best]), found[best]);
        }
        if (enemies.first && (float)(frameNm - actionFrame) <= 29.639998f) {
            GameObject *o = firstEnemy();
            turnToFace(0, o->pos);
        }
        float lunge = 0.433f;
        if (attackMode == 2)
            lunge = 0.567f;
        if ((float)(frameNm - actionFrame) <= lunge * 60.0f)
            playerMove(4, p, 0);
        else
            playerMove(3, p, 0);
        int now = frameNm - actionFrame;
        int strike = 0;
        int whoosh = 0;
        int shout = 0;
        if (netNetworkMode) {
            strike = now == 1;
            if (!netPlayerIsLocal(slot) || (flags & 0x20000)) {
                whoosh = now == 6;
                if (now == 9)
                    shout = 1;
            }
        } else {
            if (now == 16) {
                strike = 1;
                extra = 1;
            }
            whoosh = now == 6;
            shout = now == 9;
        }
        if (me->animSet == 2 && now >= hits[4]) {
            short edge = 0x4000 - (now - hits[4]) * 1800;
            for (ListSafeIterator it(&sweepTargets, 0); it.back; it.next()) {
                __listNode *n = it.back;
                GameObject *o = (GameObject *)n->object;
                if ((short)(0x4000 - iatan2(o->pos.x - pos.x, o->pos.y - pos.y) - heading) < edge) {
                    playerAttackEnemy((GameObject *)n->object, 0, 0.0f, 0);
                    listRemove(n);
                }
            }
            attackMode = 0;
        } else if (strike) {
            if (enemies.first)
                playerAttackEnemy(firstEnemy(), extra, 0.0f, 0);
            attackMode = 0;
        }
        if (whoosh) {
            char name[64];
            if (!weapon)
                sprintf(name, "swsh_melee%d.anm", (asyncRand() & 3) + 1);
            else if (weapon->entry->flags & 8) {
                if (!(weapon->flags & 0x20000000))
                    sprintf(name, "swsh_mtl_large%d.anm", (asyncRand() & 3) + 1);
                else
                    sprintf(name, "swsh_mtl_small%d.anm", (asyncRand() & 3) + 1);
            } else {
                if (weapon->flags & 0x20000000)
                    sprintf(name, "swsh_wood_small%d.anm", (asyncRand() & 3) + 1);
                else
                    sprintf(name, "swsh_wood_large%d.anm", (asyncRand() & 3) + 1);
            }
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
        }
        if (shout) {
            if (me->animSet == 5)
                playerPlaySound(slot, 16);
            else if (me->animSet == 0)
                playerPlaySound(slot, 18);
            else if (me->animSet == 2)
                playerPlaySound(slot, 14);
            else if (me->animSet == 1)
                playerPlaySound(slot, 15);
            else if (me->animSet == 3)
                playerPlaySound(slot, 17);
        }
        float sooner = faster * 60.0f * 0.5f;
        float earliest = 0.0f;
        if (17.399998f < sooner)
            sooner = 17.399998f;
        if (me->animSet == 2)
            earliest = 22.02f - sooner;
        else if (me->animSet == 1)
            earliest = 22.02f - sooner;
        else if (me->animSet == 3)
            earliest = 22.02f - sooner;
        else if (me->animSet == 7)
            earliest = 17.616f - sooner;
        else if (me->animSet == 5)
            earliest = 22.02f - sooner;
        else if (me->animSet == 0)
            earliest = 22.02f - sooner;
        else if (me->animSet == 4)
            earliest = 22.02f - sooner;
        else if (me->animSet == 6)
            earliest = 22.02f - sooner;
        if (p->pressed & (attackButton[slot] | held)) {
            if (p->pressed & held) {
                PlayerGold::SkillSlot *s = 0;
                if (held & spellButton1[slot])
                    s = &player[slot].skillSlots[player[slot].quickSpell[0]];
                if (held & spellButton2[slot])
                    s = &player[slot].skillSlots[player[slot].quickSpell[1]];
                if (!strcmp(s->name, "newstyle"))
                    castNewStyle((spellStruct *)s);
            }
            if ((float)(frameNm - actionFrame) > earliest) {
                blowCount++;
                if ((signed char)blowCount > swings - 1)
                    blowCount = swings - 1;
                if (attackMode != 2)
                    attackMode = 1;
                wantsBlock = 0;
                playerFindRandomAttackAnim(me->animSet);
                char name[100];
                if (me->animSet == 0)
                    sprintf(name, "ohw_atakseq%d.anm", lastAttackAnim);
                else if (me->animSet == 5)
                    sprintf(name, "nw_atakseq%d.anm", lastAttackAnim);
                else if (me->animSet == 2)
                    sprintf(name, "dha_atakseq%d.anm", lastAttackAnim);
                else if (me->animSet == 1)
                    sprintf(name, "dhs_atakseq%d.anm", lastAttackAnim);
                else if (me->animSet == 3)
                    sprintf(name, "l_atakseq%d.anm", lastAttackAnim);
                else if (me->animSet == 7)
                    sprintf(name, "dw_atakseq%d.anm", lastAttackAnim);
                else if (me->animSet == 4)
                    sprintf(name, "b_attackb.anm");
                else if (me->animSet == 6)
                    sprintf(name, "nw_atakseq3.anm");
                if (me->animSet == 4 || me->animSet == 6) {
                    if ((float)(frameNm - actionFrame) > 39.599995f) {
                        playerFindTarget(60.0f);
                        if (enemies.first) {
                            if (me->animSet == 4)
                                blowTime = 0.9f;
                            animAddTransitionTo(&animation, (AnimationHeader *)lumpFindResource(resources->id, name), 0.1f, 0x802);
                            actionFrame = frameNm;
                        }
                    } else if ((float)(frameNm - actionFrame) > 53.999997f) {
                        action = PLAYER_IDLE;
                    }
                } else {
                    blowTime = 1.6f;
                    animAddTransitionTo(&animation, (AnimationHeader *)lumpFindResource(resources->id, name), 0.1f, 0x802);
                    actionFrame = frameNm;
                }
            }
        } else if (wantsBlock == 1 || ((p->pressed & blockButton[slot]) && !(levelFlags & 0x10000000))) {
            if (playerCanBlock(slot, action))
                action = PLAYER_BLOCKING;
            else
                hudSetInfoMessage(textGetString("ErrorBlocking"), 180, -1, 0);
        }
        if ((float)(frameNm - actionFrame) >= earliest) {
            PlayerGold::SkillSlot *s = chosenSpell(slot);
            if (s && s->skill == 37 && (p->pressed & player[slot].spellButtons))
                cutShort = 1;
        }
        if ((sqrtf(p->leftX * p->leftX + p->leftY * p->leftY) > 0.8f && (float)(frameNm - actionFrame) >= 39.299996f) ||
            (float)(frameNm - actionFrame) >= blowTime * 60.0f || cutShort) {
            turnSpeed = 1.4f;
            attackMode = 0;
            for (int i = 4; i <= animation.count - 1; i++) {
                animation.slots[i].weightOut = 1.0f;
                animation.slots[i].weightOutStep = -0.08333333f;
            }
            action = PLAYER_IDLE;
            actionFrame = frameNm;
        }
        playerEvadeHandler(p);
        break;
    }
    case PLAYER_STUNNED:
        if (castStage) {
            if (spellSound != -1) {
                soundStopSound(spellSound);
                spellSound = -1;
            }
            spellAlphaInc[slot] = -1;
            lightInc[slot] = -0.05f;
            animation.slots[animation.count - 2].weightOutStep = -0.05833333f;
            castStage = 0;
        } else if (canEvade) {
            animation.slots[animation.count - 2].weightOutStep = -0.05833333f;
            canEvade = 0;
        }
        playerAdvanceAnimation(1.0f);
        if (!(animation.status & 8)) {
            shotKind = 0;
            attackMode = 0;
            actionFrame = frameNm;
            action = PLAYER_IDLE;
            released = 0;
        }
        break;
    case PLAYER_DEAD:
        if (spellSound != -1) {
            soundStopSound(spellSound);
            spellSound = -1;
        }
        spellAlphaInc[slot] = -1;
        lightInc[slot] = -0.05f;
        if ((double)(frameNm - actionFrame) == 180.0) {
            Point3 mid, left, right;
            modelGetCharAttachmentPos(modelHeader, pos, heading, &animation, 0, &left, 0, 1.0f);
            modelGetCharAttachmentPos(modelHeader, pos, heading, &animation, 1, &right, 0, 1.0f);
            mid.x = (left.x + right.x) * 0.5f;
            mid.y = (left.y + right.y) * 0.5f;
            Point3 spot(mid.x, mid.y, pos.z);
            floorAdd(spot, syncRand(), (float)(syncRandBelow(10) + 25), 0, 1);
        }
        playerAdvanceAnimation(1.0f);
        break;
    case PLAYER_SPECIAL_ATTACK: {
        PlayerGold::SkillSlot *s = chosenRealSpell(slot);
        playerAdvanceAnimation(1.0f);
        if (netNetworkMode)
            playerMove(6, p, 0);
        else
            playerMove(1, p, 0);
        if (s && !strcmp(s->name, "newstyle")) {
            Skill *k = skills[s->skill];
            if (!k->canCast(this))
                break;
            if (castStage >= 2) {
                if (s->kind == 1) {
                    float cost = k->getEnergyCost(getSkillRank(s->skill));
                    player[slot].energy.current -= cost * 0.016666666f;
                }
                if (!((short)animation.status & 0x8000)) {
                    castStage = 0;
                    action = PLAYER_IDLE;
                }
                break;
            }
            int which = animFindComponentWithFlags(&animation, 0x8000);
            float from = 1.0f;
            if (netNetworkMode)
                from = 0.5f;
#ifdef FAYDARK_PC
            if (which < 0 && k->kind != 6)          // something took the animation away since: once more, slots[which] is far outside
                castStage = 0;
#endif
            if (castStage == 0 && which < 0) {
                if (k->kind != 6)
                    animAddTransitionTo(&animation, (AnimationHeader *)resources[player[slot].animSet * 13 + 13].anim, 0.1f, 0x8003);
                castStage = 1;
            } else if (castStage == 1) {
                if (k->kind == 6 || animation.slots[which].weightIn >= from) {
                    castStage = 2;
                    castNewStyle((spellStruct *)s);
                    if (k->kind == 0) {
                        animation.slots[which].weightOut = minF(animation.slots[which].weightOut, 1.0f);
                        animation.slots[which].weightOutStep = -0.05833333f;
                    }
                }
            }
            break;
        }
        Point3 mid, left, right;
        modelGetCharAttachmentPos(modelHeader, pos, heading, &animation, 0, &left, 0, 1.0f);
        modelGetCharAttachmentPos(modelHeader, pos, heading, &animation, 1, &right, 0, 1.0f);
        mid.x = (left.x + right.x) * 0.5f;
        mid.y = (left.y + right.y) * 0.5f;
        mid.z = (left.z + right.z) * 0.5f;
        if (castStage == 0)
            spellAlphaInc[slot] = 1;
        if (!s)
            break;
        if (s->kind == 1) {
            if (castStage == 0) {
                if (s->skill == 9) {
                    haloColor[slot][0] = 100;
                    haloColor[slot][1] = 200;
                    haloColor[slot][2] = 255;
                    castLightColor[slot][0] = 0;
                    castLightColor[slot][1] = 310;
                    castLightColor[slot][2] = 510;
                    castLightColor[slot][3] = -96;
                }
                lightIntensity[slot] = 0.0f;
                lightInc[slot] = 0.05f;
                animAddTransitionTo(&animation, (AnimationHeader *)resources[player[slot].animSet * 13 + 13].anim, 0.1f, 0x8003);
            }
            castStage = 1;
            if (!(p->buttons & player[slot].spellButtons)) {
                if (spellSound != -1) {
                    soundStopSound(spellSound);
                    spellSound = -1;
                }
                spellAlphaInc[slot] = -1;
                lightInc[slot] = -0.05f;
                action = PLAYER_IDLE;
                animation.slots[animation.count - 1].weightOutStep = -0.05833333f;
                castStage = 0;
            }
        } else if (s->kind == 2) {
            if (castStage == 0) {
                haloColor[slot][0] = s->haloColor[0];
                haloColor[slot][1] = s->haloColor[1];
                haloColor[slot][2] = s->haloColor[2];
                castLightColor[slot][0] = s->lightColor[0];
                castLightColor[slot][1] = s->lightColor[1];
                castLightColor[slot][2] = s->lightColor[2];
                castLightColor[slot][3] = s->lightColor[3];
                lightIntensity[slot] = 0.0f;
                lightInc[slot] = s->lightInc;
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_cas_curelw.anm"), player[slot].creature, 1.0f);
                animAddTransitionTo(&animation, (AnimationHeader *)resources[player[slot].animSet * 13 + 13].anim, 0.1f, 0x8003);
                castStage = 1;
            }
            if (animation.slots[animation.count - 1].weightIn >= 10.0f) {
                soundStopSound(spellSound);
                spellSound = -1;
                spellAlphaInc[slot] = -1;
                lightInc[slot] = -0.05f;
                action = PLAYER_IDLE;
                animation.slots[animation.count - 1].weightOutStep = -0.05833333f;
                castStage = 0;
            }
        } else if (s->kind == 0) {
            if (castStage == 0) {
                if (s->skill == 26) {
                    glowFrame = actionFrame;
                    player[slot].creature->timers[11] = 41;
                } else if (s->skill == 27) {
                    glowFrame = actionFrame;
                    new (blockAlloc(sizeof(LightEffect))) LightEffect(pos + Point3(0.0f, 0.0f, 36.0f), 255.0f, 100.0f, 255.0f, -96.0f, 0.0f, 0.0f, 0.0f,
                                                                      0.0f, 48.0f, 353.0f, 0.0f, 1.0f, 0, 0);
                    player[slot].creature->timers[13] = s->cooldown;
                }
                lightInc[slot] = s->lightInc;
                for (int i = 0; i < 3; i++)
                    haloColor[slot][i] = s->haloColor[i];
                for (int i = 0; i < 4; i++)
                    castLightColor[slot][i] = s->lightColor[i];
                castStage = 1;
                animAddOneShot(&animation, (AnimationHeader *)resources[player[slot].animSet * 13 + 13].anim, 0.1f, 0.1f, 0x8022);
            } else if (castStage != 2 && animation.slots[animation.count - 1].weightIn >= 1.0f) {
                castStage = 2;
                switch (s->skill) {
                case 25:
                    new (blockAlloc(sizeof(Root))) Root(mid, heading, this, 30.0f, 0);
                    break;
                case 26:
                    if (player[slot].creature->timers[12] > 0) {
                        player[slot].creature->timers[12] = 0;
                    } else {
                        new (blockAlloc(sizeof(LightEffect))) LightEffect(pos + Point3(0.0f, 0.0f, 36.0f), 255.0f, 100.0f, 255.0f, -96.0f, 0.0f, 0.0f,
                                                                          0.0f, 0.0f, 48.0f, 353.0f, 0.0f, 1.0f, 0, 0);
                        new (blockAlloc(sizeof(UnholyAura))) UnholyAura(pos, this, 50.5f, 0);
                    }
                    break;
                case 21: {
                    static ParticleDef repulsionParticle(110, 107, 154, 159, 111, 107, 161, 0, 40.648f, 80.793f, 0.0f, 1, 1, 9, 0);
                    for (int a = 0; a <= 0xFFFF; a += 300) {
                        Point3 vel;
                        vel.x = icos(a) * 100.0f;
                        vel.y = isin(a) * 100.0f;
                        vel.z = 0.0f;
                        Point3 at = pos + Point3(0.0f, 0.0f, 36.0f);
                        P_AddParticle(&repulsionParticle, &at, &vel, 0.0f);
                    }
                    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_cas_repulsion.anm"), player[slot].creature, 1.0f);
                    new (blockAlloc(sizeof(LightEffect))) LightEffect(pos + Point3(0.0f, 0.0f, 36.0f), 0.0f, 155.0f, 255.0f, -96.0f, 0.0f, 0.0f, 0.0f,
                                                                      0.0f, 180.0f, 144.0f, 0.0f, 0.8f, 0, 0);
                    int damage = (int)powf((float)(playerGetFeatRank(slot, 0x8000LL) * 5), 1.1f);
                    objectRadialDamage(this, pos, s->damageMax + damage, 60.0f, 240.0f,
                                       0x100900, 64, 0);
                    break;
                }
                }
            }
            if (!(animation.status & 0x20)) {
                if (spellSound != -1) {
                    soundStopSound(spellSound);
                    spellSound = -1;
                }
                action = PLAYER_IDLE;
                spellAlphaInc[slot] = -1;
                castStage = 0;
            }
        }
        break;
    }
    }
    if (lightIntensity[slot] > 0.0f) {
        lightActivate(&light4F4);
        PlayerGold::SkillSlot *s;
        if (player[slot].spellHand == 0)
            s = &player[slot].skillSlots[player[slot].quickSpell[0]];
        else if (player[slot].spellHand == 1)
            s = &player[slot].skillSlots[player[slot].quickSpell[1]];
        else
            s = 0;
        if (!strcmp(s->name, "burninghands") && !recallOn) {
            light4F4.x = pos.x + icos(heading) * 40.0f;
            light4F4.y = pos.y + isin(heading) * 40.0f;
        } else {
            light4F4.x = pos.x;
            light4F4.y = pos.y;
        }
        light4F4.z = pos.z + 36.0f;
        lightUpdatePosition(&light4F4);
        setRadius(&light4F4, (float)((int)(isin(frameNm * 6000) * 4.0f) + 180));
        int red = (int)((float)castLightColor[slot][0] * lightIntensity[slot]);
        int green = (int)((float)castLightColor[slot][1] * lightIntensity[slot]);
        int blue = (int)((float)castLightColor[slot][2] * lightIntensity[slot]);
        int fourth = (int)((float)castLightColor[slot][3] * lightIntensity[slot]);
        light4F4.worldCol[0] = red;
        light4F4.worldCol[1] = green;
        light4F4.worldCol[2] = blue;
        light4F4.worldCol[3] = fourth;
        light4F4.colR = red;
        light4F4.colG = green;
        light4F4.colB = blue;
        light4F4.colA = fourth;
    }
    if (player[slot].hp > 0.0f)
        runNewStyleSpells(p);
    if (!(flags & 0x20000)) {
        if (player[slot].blank.zonePrevent)
            player[slot].blank.zonePrevent--;
        if (player[slot].blank.busy) {
            player[slot].blank.busy--;
            if (!player[slot].blank.busy)
                flags &= ~0x400000;
        }
        if (player[slot].blank.leaveVehicle)
            player[slot].blank.leaveVehicle--;
    }
}
