// Unit main/NPC.
#include "gameobject.h"
#include "net.h"
#include "world.h"
#include "netlobby.h"
#include "vec.h"

void objectAddToSlowRunList(GameObject *o);
extern "C" char *strcpy(char *, const char *);
void *lumpFindResource(char *lump, char *name);
void animRandomizeTime(AnimationState *a);
extern char playedStinger;

// Members by where they are in the object (`self`).
#ifdef FAYDARK_PC
#define AT(offset, member) ((char *)&member)
#define NPC_NAME f42C
#else
#define AT(offset, member) (self + offset)
#define NPC_NAME (lumpName + 0x6C)
#endif

NPC::NPC(Point3 pos, short heading, char *name, char *model, char *tex, char *idle, int v, float speed, char **tags)
    : Creature(pos, heading, 0, 8.0f, tags)
{
    char *self = (char *)this;
    turnSpeed = 0.7f;
    strcpy(AT(0x3C0, lumpName), name);
    strcpy(AT(0x3E0, modelName), model);
    strcpy(AT(0x400, textureName), tex);
    *(short *)AT(0x42A, f42A) = v;
    flags |= 0x1000008;
    for (int i = 4; i >= 0; i--)
        resist[i] = 1.0f;
    c28 = 0x24;
    radius = 20.0f;
    active = 0;
    *(void **)AT(0x420, model) = lumpFindResource(AT(0x3C0, lumpName), AT(0x3E0, modelName));
    *(void **)AT(0x424, texture) = lumpFindResource(AT(0x3C0, lumpName), AT(0x400, textureName));
    state = 0;
    flags |= 0x100000;
    turnSpeed = 0.5f;
    moveSpeed = speed;
    *(int *)AT(0x470, f470) = 0;
    animInitState(&animation);
    if (lumpFindResource(AT(0x3C0, lumpName), idle)) {
        animAdd(&animation, (AnimationHeader *)lumpFindResource(AT(0x3C0, lumpName), idle), 1);
        animRandomizeTime(&animation);
    }
    activeChunks = modelGetActiveChunks(*(_modelHeader **)AT(0x420, model), 0);
    objectAddToSlowRunList(this);
    if (!findTagString("showName", 0))
        flags &= ~0x100000;
    playedStinger = 0;
    finishConstruction();
}

extern "C" int sprintf(char *buf, const char *fmt, ...);
extern "C" int strcmp(const char *, const char *);
void *objectFindAnimation(GameObject *o, char *name);
void objectAddToRunList(GameObject *o);

// Placed from the level: the lump, model, texture and name come from the object's tags (a "npc.lmp" lump means none given).
NPC::NPC(Point3 pos, short heading, char **tags) : Creature(pos, heading, 0, 8.0f, tags)
{
    char *self = (char *)this;
    radius = 20.0f;
    c28 = 0x24;
    flags |= 0x1000008;
    flags |= 0x100000;
    turnSpeed = 0.5f;
    moveSpeed = 60.0f;
    state = 0;
    *(int *)AT(0x470, f470) = 0;
    if (!findTagString("name", 0))
        strcpy(NPC_NAME, "npc");
    else
        strcpy(NPC_NAME, findTagString("name", 0));
    if (findTagString("lumpname", 0))
        sprintf(lumpName, "%s.lmp", findTagString("lumpname", 0));
    else
        sprintf(lumpName, "%s.lmp", NPC_NAME);
    if (!strcmp(lumpName, "npc.lmp")) {
        objectAddToDeleteList(this);
        return;
    }
    if (findTagString("wakname", 0))
        sprintf(AT(0x3E0, modelName), "%s.vif", findTagString("wakname", 0));
    else
        sprintf(AT(0x3E0, modelName), "%s.vif", NPC_NAME);
    *(void **)AT(0x420, model) = lumpFindResource(lumpName, AT(0x3E0, modelName));
    if (findTagString("rawname", 0))
        sprintf(AT(0x400, textureName), "%s.tex", findTagString("rawname", 0));
    else
        sprintf(AT(0x400, textureName), "%s.tex", NPC_NAME);
    *(void **)AT(0x424, texture) = lumpFindResource(lumpName, AT(0x400, textureName));
    AnimationState *a = &animation;
    animInitState(a);
    AnimationHeader *idle = (AnimationHeader *)objectFindAnimation(this, "idle");
    if (idle) {
        animAdd(a, idle, 1);
        animRandomizeTime(a);
    }
    chunkSet = 0;
    for (int i = 0; i < 32; i++) {
        char buf[16];
        sprintf(buf, "change%d", i);
        if (findTagString(buf, 0))
            chunkSet |= 1 << i;
    }
    activeChunks = modelGetActiveChunks(*(_modelHeader **)AT(0x420, model), chunkSet);
    objectAddToRunList(this);
    active = 1;
    if (!findTagString("showName", 0))
        flags &= ~0x100000;
    finishConstruction();
}

// Saves the NPC: its lump name, two more names from its record, a short at 0x42A, the chunk set and the speed.
int NPC::msg_save(char *buf)
{
    char *start = buf;
    *(int *)buf = objectSaveAddToStringPool(lumpName);
    buf += 4;
    *(int *)buf = objectSaveAddToStringPool(modelName);
    buf += 4;
    *(int *)buf = objectSaveAddToStringPool(textureName);
    buf += 4;
    *(int *)buf = f42A;
    buf += 4;
    *(int *)buf = chunkSet;
    buf += 4;
    *(float *)buf = moveSpeed;
    buf += 4;
    return buf - start;
}

extern "C" char *strcpy(char *, const char *);
extern char playedStinger;
void *lumpFindResource(char *lump, char *name);
void *objectFindAnimation(GameObject *o, char *name);
void animRandomizeTime(AnimationState *a);

// Reads back what msg_save wrote, then loads the model and texture it names and starts the idle animation.
int NPC::msg_load(char *buf)
{
    char *start = buf;
    char *self = (char *)this;
    AnimationState *a = (AnimationState *)AT(0x120, animation);
    char *n0 = AT(0x3C0, lumpName);
    char *n1 = AT(0x3E0, modelName);
    char *n2 = AT(0x400, textureName);
    buf += 4;
    strcpy(n0, objectSaveGetFromStringPool(*(int *)(buf - 4)));
    buf += 4;
    strcpy(n1, objectSaveGetFromStringPool(*(int *)(buf - 4)));
    buf += 4;
    strcpy(n2, objectSaveGetFromStringPool(*(int *)(buf - 4)));
    buf += 4;
    int shortVal = *(int *)(buf - 4);
    buf += 4;
    int set = *(int *)(buf - 4);
    buf += 4;
    float speed = *(float *)(buf - 4);
    *(short *)AT(0x42A, f42A) = shortVal;
    moveSpeed = speed;
    chunkSet = set;
    *(void **)AT(0x420, model) = lumpFindResource(n0, n1);
    *(void **)AT(0x424, texture) = lumpFindResource(n0, n2);
    animInitState(a);
    AnimationHeader *idle = (AnimationHeader *)objectFindAnimation(this, "idle");
    if (idle) {
        animAdd(a, idle, 1);
        animRandomizeTime(a);
    }
    activeChunks = modelGetActiveChunks(*(_modelHeader **)AT(0x420, model), chunkSet);
    playedStinger = 0;
    return buf - start;
}

extern "C" int strcasecmp(const char *, const char *);
extern char cutMode;
extern char levelName[];

// The cut-scene NPCs react to triggers: sylea toggles her second chunk set, firlow on hate3 plays his idle1 animation.
void NPC::msg_trigger(int id)
{
    char *self = (char *)this;
    if (cutMode && !strcasecmp(AT(0x42C, f42C), "sylea")) {
        if (id)
            chunkSet = 2;
        else
            chunkSet = 0;
        activeChunks = modelGetActiveChunks(*(_modelHeader **)AT(0x420, model), chunkSet);
    } else if (!strcasecmp(AT(0x42C, f42C), "firlow") && !strcasecmp(levelName + 0x51, "hate3")) {
        *(int *)AT(0x470, f470) = 1;
        animAddTransitionTo((AnimationState *)AT(0x120, animation), (AnimationHeader *)lumpFindResource(AT(0x3C0, lumpName), "idle1.anm"), 0.1f, 3);
    } else {
        Creature::msg_trigger(id);
    }
}

void animGlobalSync(AnimationState *a);

// The empty case 2 is what gives retail's order of tests.
// 0 idle (firlow after his trigger uses idle1), 1 wander: pick a destination and walk there.
void NPC::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    int s = newState;
    switch (s) {
    case 0: {
        AnimationHeader *h = 0;
        if (f470 && !strcasecmp(f42C, "firlow"))
            h = (AnimationHeader *)lumpFindResource(lumpName, "idle1.anm");
        if (!h)
            h = (AnimationHeader *)objectFindAnimation(this, "idle");
        if (h)
            animAddTransitionTo(&animation, h, 0.1f, 3);
        break;
    }
    case 1:
        wanderTarget = getSmartRandomDestination(200);
        if (state != s) {
            animAddTransitionTo(&animation, (AnimationHeader *)lumpFindResource(lumpName, "walk.anm"), 0.1f, 0x803);
            animGlobalSync(&animation);
        }
        break;
    case 2:
        break;
    }
    state = newState;
}

void animGlobalSync(AnimationState *a);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
extern GameObject::resourceMap rondoResourceMap[];
void objectAddToRunList(GameObject *o);

Rondo::Rondo(Point3 pos, short heading, char **tags) : Creature(pos, heading, rondoResourceMap, 10.0f, tags)
{
    int fl = flags | 0x1000000;
    long long f6 = flags64 | 0x400040000LL;
    turnSpeed = 1.2f;
    radius = 20.0f;
    createdFrame = frameNm;
    flags = fl;
    flags64 = f6;
    charmTimer = -1;
    moveSpeed = 0.0f;
    damageTaken = 0.0f;
    active = 0;
    state = 0;
    f100 = 0;
    f3C4 = 0;
    setParameters(1.5f, 1.5f, 1.5f, 1.5f, 1.5f, 1);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[5].anim, 1);
    chunkSet = 1;
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, 1);
    active = 1;
    objectAddToRunList(this);
    setAnimEventFlags(3, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    finishConstruction();
}

// Rondo's states: 0 idle (waits a while, then 5 when triggered), 1 wander, 5/9 triggered idle, 6/8 one-shot gestures,
// 7 look at an enemy in the zone, 10 run death and idle.
void Rondo::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    switch (newState) {
    case 0:
        f100 = stunStart + eRand() % 120 + 120;
        if (f3C4)
            goto triggered;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[5].anim, 0.1f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        f100 = stunStart + eRand() % 120 + 300;
        if (flags64 & 0xC00000)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[9].anim, 0.1f, 0x803);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[13].anim, 0.1f, 0x803);
        animGlobalSync(&animation);
        break;
    case 7: {
        GameObject *e = alternateEnemyInZone(0.0f, 100.0f, heading, 0x7FFF);
        if (e) {
            listDestroy(&f3C0);
            listOnewayLink(&f3C0, LINKS(e), e);
            animAddTransitionTo(&animation, (AnimationHeader *)resources[9].anim, 0.1f, 0x803);
            f100 = stunStart + 120;
        } else {
            newState = state;
        }
        break;
    }
    case 6:
        animAddOneShot(&animation, (AnimationHeader *)resources[3].anim, 0.1f, 0.1f, 8);
        break;
    case 8:
        if (state == 9) {
            newState = state;
        } else {
            animAddOneShot(&animation, (AnimationHeader *)resources[4].anim, 0.1f, 0.1f, 0x10);
        }
        break;
    case 5:
    case 9:
    triggered:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, 0.1f, 3);
        break;
    case 10:
        death();
        animAddTransitionTo(&animation, (AnimationHeader *)resources[5].anim, 0.1f, 6);
        break;
    default:
        state = 0;
        break;
    }
    state = newState;
}

// Each frame: state 0 goes wandering (1) when it is far from home or has idled long enough, 1 walks to its target and then
// back to 0, 7 flees a linked enemy until its timer is over, 6 swings at its enemy, and 10 (dying) leaves the run list.
void Rondo::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    objectActivationCheck(600);
    int adv = creatureAdvanceAnimation(1.0f);
    slideBack(0.3f);
    updateEnemy();
    switch (state) {
    case 0:
        if (bFarFromHome())
            setState(1);
        else if (alternateEnemyInZone(0.0f, 20.0f, heading, 0x7FFF))
            setState(6);
        else if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        if (alternateEnemyInZone(0.0f, 20.0f, heading, 0x7FFF))
            setState(6);
        else if (steerAndRouteToPosition(wanderTarget))
            setState(0);
        else {
            if (f100 >= stunStart)
                break;
            setState(0);
        }
        break;
    case 7:
        if (f100 >= stunStart && f3C0.first)
            flee2((GameObject *)f3C0.first->object);
        else
            setState(0);
        break;
    case 5:
        if (bExitStatePersueIdle())
            setState(0);
        break;
    case 6:
        if (enemies.first) {
            if (adv & 1)
                produceMeleeDamage(36.0f, statA, statB, statC, 1, 0);
            turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            setState(0);
        break;
    case 8:
        if (!(animation.status & 0x10))
            setState(0);
        break;
    case 9:
        if (stunEnd < stunStart)
            setState(0);
        break;
    case 10:
        if (animation.status & 0x80)
            objectRemoveFromRunList(this);
        break;
    default:
        setState(0);
        break;
    }
}

// Whether the game camera is following the players.
static inline bool cameraFollows() { return gameCam->mode == 1; }

// Draws Rondo, then a bobbing exclamation mark over his head while his script says so (as in Gnome::msg_draw).
void Rondo::msg_draw()
{
    draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    if (!gameCam)
        return;
    if (cameraFollows()) {
        if (findTagString("exclamation", 0)) {
            if (scriptStart(findTagString("exclamation", 0)) == 1) {
                Point3 p(pos.x, pos.y, pos.z + 72.0f);
                if (findTagString("exclamationShort", 0))
                    p.z = pos.z + 48.0f;
                Point3 q;
                Point3 *pq = &q;
                float w = matTransform(pq, &worldViewMatrix, &p);
                float inv = 1.0f / w;
                pq->x *= inv;
                pq->y *= inv;
                pq->z *= inv;
                _texture *tex = (_texture *)lumpFindResource("icons.lmp", "exclaim.tex");
                int y = (int)q.y + 0xA6;
                int x = (int)(q.x * 0.5f) + 0x125;
                textureDrawColor(tex, x, y, 5, ((int)(isin(frameNm << 10) * 16.0f + 112.0f) << 24) | 0x808080);
            }
        }
    }
}

// Rondo: the trigger wakes it up in state 2 with its second chunk set showing.
void Rondo::msg_trigger(int id)
{
    if (id == 0) {
        chunkSet = 2;
        activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, 2);
        f3C4 = 1;
    }
}

// The particles of the unit.
#include "particle.h"
ParticleDef kingParticle(114, 108, 26, 118, 133, 73, 97, 1, 6.0f, 5.0f, 0.05f, 3, 1, 9, 0);
