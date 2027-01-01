// main/Player's constructor, in a file of its own: it names parts of the class that the other files of the unit do not use.
#include "net.h"
#include "item.h"
#include "player.h"
#include "pad.h"
#include "gameobject.h"
#include "lightset.h"

struct _worldHeader;
extern _worldHeader *world;
extern int nmPlayers;
extern int levelFlags;
extern char thereIsACutPlayer;
extern char *selectLumpName;
extern char *racePrefix[10];
extern GameObject::resourceMap *typeToResource[10];
extern "C" int sprintf(char *dst, const char *fmt, ...);
extern "C" void *memset(void *p, int c, __SIZE_TYPE__ n);
void *lumpFindResource(char *lump, char *name);
void lightDeactivate(Light *l);
void animInitState(AnimationState *a);
void resetPlayerAnimations(int p);
void objectAddToRunList(GameObject *o);
float worldFindHeight(_worldHeader *w, Point3 at, float radius);
void enumerateAlivePlayers();

#define SLOT_ANIM(i) (*(AnimationHeader **)&animation.slots[i].anim)
#define SET_ANIM(i) ((AnimationHeader *)resources[i].anim)

// A player's character: its light, the models and textures of its hair, beard and body by race and looks, the animations of its weapon
// style, and its place on the ground. `cut` is for the one that only stands in a cut scene.
// INFERRED (config/inferred.txt): `animSet == 0` has a branch of its own with the same animation as the default. Exact (552 of 552, and in the European
// build), but so are other sources (below). The compiler joins them and nothing is left of the test. Without it only two saved registers change places (the 2 of
// `action` is in $s1 in retail, `base` in $s2): the arm makes `base` live 11 instructions longer, so that it ranks behind the 2. Of the tests tried only one
// against 0 leaves nothing. For it: the same programmers' SpellAncestralCall has such a chain over animSet whose default repeats the text of an arm, and there
// retail shows it (0x2a76f8: style 5, and 0x2a7798: every other, both "nw_warcry.anm"); it names style 0 for "ohw_" (0x2a76d4), as Player::msg_run does.
// Against it: the chain over the same names in Player::playerPlayRandomIdle (isolated.cpp) and the one over "_idleb" in inventoryload.cpp had no such arm:
// with it they would have 6 and 7 other instructions. resetPlayerAnimations comes out the same with and without it.
// As exact in USA, Europe and Spain, and possible in the beta and the demo: a test of the looked-up animation in every branch before it is stored, whose body
// is found dead late (two instructions in each of six branches: 12), or the animation stored twice. `base` has to live 100 to 102 instructions; it lives 90.
// No message with a text of its own stood in the branches: the compiler keeps such texts, and retail's six names follow one another without a gap.
Player::Player(Point3 at, short heading, int p, int cut)
    : Creature(at, heading, typeToResource[player[p].texIndex], 13.0f, 0), light4B8(at, 188, 188, 188, -64, 300.0f, 0.0f)
{
    if (nmPlayers >= 2 || coreForceSmallCharacters)
        selectLumpName = "select2.lmp";
    else
        selectLumpName = "select.lmp";
    if (cut)
        thereIsACutPlayer = 1;
    spellSound = -1;
    cutPlayer = cut;
    c28 = 0x30;
    if (!(levelFlags & 0x24800000)) {
        lightDeactivate(&light4B8);
    } else {
        light4B8.radius = 252.0f;
        light4B8.intensity = 1.0f / (252.0f * 252.0f);
        if (levelFlags & 0x800000) {
            light4B8.colR /= 2;
            light4B8.colG /= 2;
            light4B8.colB /= 2;
            light4B8.colA /= 2;
        }
    }
    if ((signed char)player[p].look0 == -1) {
        hair = 0;
        hairTexture = 0;
    } else {
        char name[0x80];
        sprintf(name, "%s_hair%da.vif", racePrefix[player[p].texIndex], (signed char)player[p].look0 + 1);
        hair = (_modelHeader *)lumpFindResource(selectLumpName, name);
        sprintf(name, "%s_hair%d%c.tex", racePrefix[player[p].texIndex], (signed char)player[p].look0 + 1, (signed char)player[p].look1 + 'a');
        hairTexture = (_texture *)lumpFindResource(selectLumpName, name);
    }
    if ((signed char)player[p].look2 == -1) {
        beard = 0;
        beardTexture = 0;
    } else {
        char name[0x80];
        sprintf(name, "%s_beard%da.vif", racePrefix[player[p].texIndex], (signed char)player[p].look2 + 1);
        beard = (_modelHeader *)lumpFindResource(selectLumpName, name);
        sprintf(name, "%s_beard%d%c.tex", racePrefix[player[p].texIndex], (signed char)player[p].look2 + 1, (signed char)player[p].look1 + 'a');
        beardTexture = (_texture *)lumpFindResource(selectLumpName, name);
    }
    char name[0x80];
    sprintf(name, "%s_bodyv1.vif", racePrefix[player[p].texIndex]);
    modelHeader = (_modelHeader *)lumpFindResource(selectLumpName, name);
    sprintf(name, "%s_bodyv%d.tex", racePrefix[player[p].texIndex], (signed char)player[p].look3 + 1);
    bodyTexture = (_texture *)lumpFindResource(selectLumpName, name);
    flags |= 0x1004040;
    slot = p;
    if (!cutPlayer) {
        scePrintf("player unnulled\n");
        player[slot].creature = this;
    }
    turnSpeed = 1.4f;
    radius = 12.0f;
    for (int i = 0; i < 5; i++)
        resist[i] = 0.0f;
    for (int i = 0; i < 4; i++) {
        ambientOffset[i] = 0.0f;
        glowColor[i] = 0.0f;
    }
    for (int i = 0; i < 16; i++)
        timers[i] = 0;
    lastAttackAnim = 1;
    blowTime = 1.6f;
    f46B = 0;
    idleLimit = slot * 2700 + 3600;
    f46C = 0;
    released = 0;
    castStage = 0;
    f471 = 0;
    inAir = 0;
    canEvade = 0;
    evadeTime = 0;
    wantsBlock = 0;
    lastHit = 0;
    castDelay = 0;
    idling = 0;
    idleFrames = 0;
    dropping = 0;
    shotKind = 0;
    shotSpell = 0;
    action = PLAYER_IDLE;
    cutShort = 0;
    int base = player[slot].animSet * 13;
    animInitState(&animation);
    resetPlayerAnimations(slot);
    animation.slots[0].weightIn = 1.0f;
    animation.slots[0].weightOut = 1.0f;
    animation.slots[0].flags = 0x1205;
    if (levelFlags & 0x10000000) {
        base = 0;
        SLOT_ANIM(0) = SET_ANIM(4);
    } else if (player[slot].animSet == 1)
        SLOT_ANIM(0) = (AnimationHeader *)lumpFindResource((char *)player[slot].creature->resources->id, "dhs_idled.anm");
    else if (player[slot].animSet == 2)
        SLOT_ANIM(0) = (AnimationHeader *)lumpFindResource((char *)player[slot].creature->resources->id, "dha_idled.anm");
    else if (player[slot].animSet == 3)
        SLOT_ANIM(0) = (AnimationHeader *)lumpFindResource((char *)player[slot].creature->resources->id, "l_idled.anm");
    else if (player[slot].animSet == 4)
        SLOT_ANIM(0) = (AnimationHeader *)lumpFindResource((char *)player[slot].creature->resources->id, "b_idled.anm");
    else if (player[slot].animSet == 7)
        SLOT_ANIM(0) = (AnimationHeader *)lumpFindResource((char *)player[slot].creature->resources->id, "dw_idled.anm");
    else if (player[slot].animSet == 0)
        SLOT_ANIM(0) = (AnimationHeader *)lumpFindResource((char *)player[slot].creature->resources->id, "ohw_idled.anm");
    else
        SLOT_ANIM(0) = (AnimationHeader *)lumpFindResource((char *)player[slot].creature->resources->id, "ohw_idled.anm");
    animation.slots[1].flags = 0x1205;
    SLOT_ANIM(1) = SET_ANIM(base + 9);
    animation.slots[1].weightIn = 0.0f;
    animation.slots[1].weightOut = 0.0f;
    animation.slots[2].flags = 0x1205;
    SLOT_ANIM(2) = SET_ANIM(base + 10);
    animation.slots[2].weightIn = 0.0f;
    animation.slots[2].weightOut = 0.0f;
    animation.slots[3].flags = 0x1205;
    SLOT_ANIM(3) = SET_ANIM(base + 11);
    animation.slots[3].weightIn = 0.0f;
    animation.slots[3].weightOut = 0.0f;
    animation.count = 4;
    objectAddToRunList(this);
    for (int i = 0; i < 6; i++) {
        resources[i * 13 + 9].anim->events[0].flags = 1;
        resources[i * 13 + 9].anim->events[1].flags = 1;
        resources[i * 13 + 11].anim->events[0].flags = 4;
        resources[i * 13 + 11].anim->events[1].flags = 4;
        resources[i * 13 + 9].anim->events[0].time = 0.25f;
        resources[i * 13 + 9].anim->events[1].time = 0.75f;
        resources[i * 13 + 11].anim->events[0].time = 0.45f;
        resources[i * 13 + 11].anim->events[1].time = 0.95f;
    }
    pos.z = worldFindHeight(world, pos, radius);
    playerRecomputeAbilityModifiers();
    for (int i = 0; i < 2; i++)
        memset(&player[slot].weaponEffect[i], 0, sizeof(player[slot].weaponEffect[i]));
    player[slot].blank.busy = 0;
    enumerateAlivePlayers();
}
