// The game's side of the balance test: a character of any class and level, its spells on a target that does not die, and its skeleton against monsters.
#include "../../src/main/skill.h"
#include "../../src/main/objectlists.h"
#include "../../src/main/gameobject.h"
#include "../../src/main/monsters.h"
#include "../../src/main/player.h"
#include "../../src/main/playergold.h"
#include "../../src/main/spells.h"
#include "../../src/main/vec.h"
#include "../../src/main/balance.h"
#include "../playtest/playtest.h"
#include "balance.h"

extern "C" int printf(const char *, ...);
GameObject *createByName(char *name, Point3 pos, short h, char **tags);
void playerRecomputeAbilityModifiers();
void playerSetSkillRank(int p, int skill, int rank);
float worldFindHeight(_worldHeader *w, Point3 at, float up);
extern int gameDifficulty, abilityTable[5][4], frameNm;
extern float worldDifficulty;
extern unsigned eRandState, syncRandState;

static Point3 place;
static char *tags[] = {(char *)"", 0};
static void frames(int n, void (*each)() = 0)
{
    const PadBytes nobody = {0, 128, 128, 128, 128, 0, 0};
    for (int i = 0; i < n; i++) {
        player[0].hp = 1e5f;                    // his own fires burn him, too
        gameFrame(&nobody);
        if (each)
            each();
    }
}
static void clearEnemies()
{
    for (int k = 0; k < 120 * 120; k++)
        for (__listNode *l = objectGrid[k / 120][k % 120].first; l; l = l->next) {
            GameObject *o = (GameObject *)l->object;
            if (o && (o->flags & 0x60) == 0x20)
                ((Creature *)o)->hitPoints = 0, ((Creature *)o)->flags |= 9;
        }
    frames(30);
}

void balanceHero(int level, int points)
{
    PlayerGold *g = &player[0];
    g->level = g->takenLevel = level;
    for (int i = 0; i < 4; i++)
        g->baseAttr[i] = abilityTable[g->charClass][i];
    g->baseAttr[0] += points, g->baseAttr[1] += points, g->baseAttr[3] += points;
    playerRecomputeAbilityModifiers();
    g->hp = g->hpv.maxHp, g->energy.current = g->energy.max;
}
void balanceVitals(float *health, float *mana) { *health = player[0].hpv.maxHp, *mana = player[0].energy.max; }
int balanceClass() { return player[0].charClass; }

static Creature *target;
static bool gas;                                // the poison of the arrow's gas counts
static float lost, away;                        // away: how far the target stands
static void hold()                              // the target stays where it is, and alive
{
    lost += 1e6f - target->hitPoints;
    target->hitPoints = 1e6f, target->pos = place + Point3(away, 0.0f, 0.0f);
    target->flash.burnTime = target->flash.flashRed = target->flash.shockTime = 0;
    if (!gas)
        target->flash.flashBlue = 0;
    objectUpdateInGrid(target);
    Creature *me = player[0].creature;
    me->pos = place, me->heading = 0;
    objectUpdateInGrid(me);
}
static Creature *monster(const char *name, Point3 at, short heading)
{
    return (Creature *)createByName((char *)name, at, heading, tags);
}

float balanceSpell(const char *name, int skill, int rank, unsigned random, float distance)
{
    away = distance, gas = skill == 45;
    clearEnemies();
    place = player[0].creature->pos;
    target = monster(name, place + Point3(away, 0.0f, 0.0f), (short)0x8000);
    if (!target)
        return -1;
    for (int i = 0; i < 5; i++)
        target->resist[i] = 0;
    target->statA = target->statB = 0, target->statE = 1;
    if (skill == 21 || skill == 22)
        target->species = 0x10;                 // these are for the undead
    target->hitPoints = 1e6f, lost = 0;
    playerSetSkillRank(0, skill, rank);
    hold();
    eRandState = syncRandState = random;
    Creature *me = player[0].creature;
    Spell *s = skills[skill]->cast(rank, me, me->pos + Point3(0.0f, 0.0f, 40.0f), 0);
    if (s && skill == 42) {                     // the touch waits for a blow, which asks it for the damage
        int least, most;
        ((SpellHarmTouch *)s)->attack(target, &least, &most);
        return (least + most) * 0.5f;
    }
    if (s)
        me->addSpell(s);
    frames(300, hold);
    const float all = lost;
    while (me->spells.first)
        delete (Spell *)me->spells.first->object;
    target->flags |= 9, target->hitPoints = 0;
    frames(skill == 17 ? 6000 : 1500);          // what the spell left behind ends, too: the hammer stays longest
    return all;
}

int balanceRiposte(int rank, float *damage)     // how often of a thousand times it hits back
{
    clearEnemies();
    place = player[0].creature->pos, away = 70;
    target = monster("Orc", place + Point3(away, 0.0f, 0.0f), (short)0x8000);
    target->statE = 1, target->hitPoints = 1e6f, lost = 0;
    int hits = 0;
    for (int i = 0; i < 1000; i++) {
        const float before = target->hitPoints;
        ((SkillRiposte *)skills[9])->handleCounter(player[0].creature, target, rank);
        hits += target->hitPoints < before, lost += before - target->hitPoints;
        if (i % 50 == 0)
            frames(30);                         // its sparks fill the memory
    }
    *damage = hits ? lost / hits : 0;
    return hits;
}
float balanceRegeneration(int feat, int skill, int rank, bool mana)     // what comes back in ten seconds
{
    PlayerGold *g = &player[0];
    if (feat)
        playerSetFeatRank(0, feat, rank);
    if (skill)
        playerSetSkillRank(0, skill, rank);
    playerRecomputeAbilityModifiers();
    float &value = mana ? g->energy.current : g->hp;
    value = 1;
    for (int i = 0; i < 600; i++)
        mana ? ((Player *)g->creature)->playerRegenerateEnergy() : ((Player *)g->creature)->playerRegenerateHealth();
    return value - 1;
}

int balanceWeapon(int skill, int rank)           // what the spell gives the weapon
{
    Creature *me = player[0].creature;
    item::description *w = player[0].weaponSets[player[0].weaponSet];
    if (!w)
        return -1;
    const int type = skill == 13 ? 0x15 : skill == 14 ? 0x16 : 0x18;
    for (int i = 0; i < 4; i++)
        if (const int had = w->attributes[i].type; had == 0x15 || had == 0x16 || had == 0x18)
            w->attributes[i].type = -1;
    delete skills[skill]->cast(rank, me, me->pos, 0);
    return getAttribute(w, type);
}

int balanceDuel(const char *name, int rank, float difficulty, int game, unsigned random, Duel *d)
{
    clearEnemies();
    worldDifficulty = difficulty, gameDifficulty = game;
    eRandState = syncRandState = random;
    Creature *me = player[0].creature;
    place = me->pos;
    Spell *s = skills[11]->cast(rank, me, place, 0);
    if (!s)
        return 0;
    Skelight *minion = 0;
    for (int k = 0; k < 120 * 120 && !minion; k++)
        for (__listNode *l = objectGrid[k / 120][k % 120].first; l; l = l->next) {
            GameObject *o = (GameObject *)l->object;
            if (o && (o->flags & 0x60) == 0x20 && (((Creature *)o)->flags64 & 0x400000) && ((Creature *)o)->hitPoints > 0)
                minion = (Skelight *)o;
        }
    if (!minion)
        return 0;
    me->addSpell(s);
    frames(60);
    Creature *enemy = monster(name, minion->pos + Point3(60.0f, 0.0f, 0.0f), (short)0x8000);
    if (!enemy)
        return 0;
    if (minion->hitPoints < minion->maxHitPoints)
        return 0;                               // somebody of the level was there first
    d->power = minion->f450, d->health = minion->hitPoints, d->least = minion->statA, d->most = minion->statB;
    d->enemyHealth = enemy->hitPoints, d->enemyLeast = enemy->statA, d->enemyMost = enemy->statB;
    me->pos = place - Point3(150.0f, 0.0f, 0.0f), objectUpdateInGrid(me);
    d->seconds = 0, d->won = 0;
    d->left = minion->hitPoints, d->enemyLeft = enemy->hitPoints;
    for (int f = 0; f < 60 * 60; f++) {
        frames(1);
        d->seconds = f / 60.0f;
        d->left = minion->hitPoints, d->enemyLeft = enemy->hitPoints;
        if (d->left <= 0 || d->enemyLeft <= 0)
            break;
    }
    d->won = d->enemyLeft <= 0;
    minion->hitPoints = 0, minion->damageTaken = 1;
    frames(1);
    me->pos = place, objectUpdateInGrid(me);
    return 1;
}
