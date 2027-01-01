// Unit main/AntQueen.
#include "monsters.h"
#include "gameobject.h"

extern int bossMeterCurrent;            // the boss's health, as the boss meter shows it
extern char bossMeterName[];            // the text key of the boss's name
extern "C" char *strcpy(char *dst, const char *src);
extern "C" int sprintf(char *dst, const char *fmt, ...);
void soundResetStream(int stream);
void soundStartMusic(char *name, int flags);

// The chunk of the model that the lost parts (mask) leave behind.
static inline GutChunk *makeChunk(Creature *s, long long mask, int flags)
{
    GutChunk *chunk = (GutChunk *)blockAlloc(0x268);
    if (chunk)
        new (chunk) GutChunk(s->pos, s->heading, (_modelHeader *)s->resources[1].anim, &s->animation,
                             (char *)s->resources[0].id, (char *)s->resources[1].id, (char *)s->resources[2].id, mask, 14, flags,
                             1.0f);
    return chunk;
}

// Marks body part `part` (0 to 7) as lost and throws what was showing of it off as a chunk, hopping up.
void Ant::loseBodyPart(int part)
{
    long long before = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    switch (part) {
    case 0:
        chunkSet |= 2;
        break;
    case 1:
        chunkSet |= 4;
        break;
    case 2:
        chunkSet |= 8;
        break;
    case 3:
        chunkSet |= 0x10;
        break;
    case 4:
        chunkSet |= 0x20;
        break;
    case 5:
        chunkSet |= 0x40;
        break;
    case 6:
        chunkSet |= 0x80;
        break;
    case 7:
        chunkSet |= 0x100;
        break;
    }
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    before &= ~activeChunks;
    GutChunk *chunk = makeChunk(this, before, 2);
    if (chunk)
        chunk->body.vel.z += 2.0f;
}

// Throws what showed of the queen's chunks off as a gut chunk, hopping up.
void AntQueen::loseBodyPart(int part)
{
    long long before = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    before &= ~activeChunks;
    GutChunk *chunk = makeChunk(this, before, 0);
    if (chunk)
        chunk->body.vel.z += 2.0f;
}

void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void animGlobalSync(AnimationState *a);

extern GameObject::resourceMap antResourceMap[];
extern GameObject::resourceMap santResourceMap[];
int strticmp(const char *a, const char *b);
void objectAddToSlowRunList(GameObject *o);

// The ant's states: 0 idle, 1 wander, 3 walk, 5 and 9 transitions, 6 and 13 attacks, 8 hurt, 10 dying (may throw a body part).
void Ant::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    if (kind == 2) {
        if (newState != 0 && newState != 5 && newState != 6 && newState != 8 && newState != 10)
            newState = 5;
    }
    switch (newState) {
    case 0:
        f100 = stunStart + eRand() % 0x78;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.3f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        moveSpeed = 140.0f;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[13].anim, 0.3f, 3);
        animGlobalSync(&animation);
        break;
    case 3:
        resetRouting();
        moveSpeed = 140.0f;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[13].anim, 0.3f, 3);
        animGlobalSync(&animation);
        break;
    case 5:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[12].anim, 0.1f, 3);
        break;
    case 6: {
        float t = 0.1f;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[12].anim, t, 3);
        if (kind == 1)
            animAddOneShot(&animation, (AnimationHeader *)resources[4 + (eRand() & 1)].anim, t, t, 8);
        else
            animAddOneShot(&animation, (AnimationHeader *)resources[4].anim, t, t, 8);
        f100 = eRand() % 15;
        f3C4 = 0;
        break;
    }
    case 13:
        animAddOneShot(&animation, (AnimationHeader *)resources[14].anim, 0.1f, 0.1f, 8);
        f3D4 = stunStart + eRand() % 0x3C + 0xB4;
        break;
    case 8:
        if ((state == 6 && (animation.status & 8)) || state == 9)
            newState = state;
        else
            animAddOneShot(&animation, (AnimationHeader *)resources[9].anim, 0.1f, 0.1f, 0x10);
        break;
    case 9:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.3f, 3);
        break;
    case 10:
        if (kind == 2)
            flags &= ~1;
        f3D0 = 0;
        if (eRand() % 3 == 0)
            loseBodyPart(eRand() & 7);
        dropTreasure(pos, heading, 36.0f, 2.0f, 1.0f, 0.1f, 1.2f, 0.25f, 0);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[6 + eRand() % 3].anim, 0.3f, 6);
        death();
        break;
    }
    state = newState;
}

extern GameObject::resourceMap antQueenResourceMap[];
void objectAddToSlowRunList(GameObject *o);

// The turnSpeed statement has to precede f58[0]: it fixes the order of the two float literals.
AntQueen::AntQueen(Point3 pos, short h, char **tags)
    : Creature(pos, h, antQueenResourceMap, (float)(int)(eRand() % 14 + 4), tags)
{
    c28 = 0x37;
    moveSpeed = 140.0f;
    turnSpeed = 1.2f;
    radius = 45.0f;
    createdFrame = frameNm;
    flags64 |= 0x8020001000LL;
    damageTaken = 0.0f;
    f3CC = 180;
    species = 0x13;
    resist[0] = 0.4f;
    active = 0;
    state = 0;
    f3D0 = stunStart + eRand() % 180 + 180;
    setParameters(48.0f, 1.4f, 4.0f, 4.2f, 10.5f, 1);
    chunkSet = 0;
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, 0);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[15].anim, 1);
    objectAddToSlowRunList(this);
    setAnimEventFlags(3, 0.2f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(4, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(5, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(6, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x13, 0.2f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    finishConstruction();
}

float icos(int a);
float isin(int a);

static inline void setPoint(Point3 *p, float x, float y, float z)
{
    p->x = x;
    p->y = y;
    p->z = z;
}

// Picks a spot 300 to 600 units from its enemy in a random direction, up to ten tries, that is level with the queen
// (the height of the ground 150 units ahead of the spot, within 12); falls back to where she is.
Point3 AntQueen::findEvadeDestination()
{
    Point3 p = pos;
    Point3 c;
    if (enemies.first) {
        int i = 0;
        do {
            short a = eRand();
            float cs = icos(a);
            GameObject *t = (GameObject *)enemies.first->object;
            int r1 = eRand();
            p.x = t->pos.x + ((int)r1 * 0.0000152587890625f * 300.0f + 300.0f) * cs;
            float sn = isin(a);
            GameObject *t2 = (GameObject *)enemies.first->object;
            int r2 = eRand();
            p.y = t2->pos.y + ((int)r2 * 0.0000152587890625f * 300.0f + 300.0f) * sn;
            p.z = pos.z;
            float cx = p.x + icos(heading - 0x7FFF) * 150.0f;
            float cy = p.y + isin(heading - 0x7FFF) * 150.0f;
            setPoint(&c, cx, cy, p.z);
            float h = worldFindHeight(world, c, radius);
            if (pos.z - 12.0f < h && h < pos.z + 12.0f)
                return p;
        } while (++i < 10);
    }
    return pos;
}

// The trigger puts the queen on the boss meter and starts the boss music, one of four tracks.
void AntQueen::msg_trigger(int id)
{
    char name[32];
    strcpy(bossMeterName, "AntQueen");
    bossMeterCurrent = (int)hitPoints;
    soundResetStream(0);
    sprintf(name, "mx_boss_generic%d_l.vag", (eRand() & 3) + 1);
    soundStartMusic(name, 0x103);
}

// The meter follows her hit points.
void AntQueen::msg_hurt(float damage, GameObject *from, int kind)
{
    Creature::msg_hurt(damage, from, kind);
    strcpy(bossMeterName, "AntQueen");
    bossMeterCurrent = (int)hitPoints;
}

// Draws the ant with its second texture when its variant is set.
void Ant::msg_draw()
{
    if (variant == 0)
        draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    else
        draw((_modelHeader *)resources[1].anim, (_texture *)resources[3].anim, 0);
}

// Reads the creature's state and the kind word; kinds 1 and 2 light it up (glow 2 and 4).
int Ant::msg_load(char *buf)
{
    char *start = buf;
    buf += Creature::msg_load(buf);
    buf += 4;
    int v = *(int *)(buf - 4);
    glowType = 0;
    *(int *)&fD0 = v;
    switch (v) {
    case 1:
        glowType = 2;
        break;
    case 2:
        glowType = 4;
        break;
    }
    return buf - start;
}

// Leans into the turn: f3D8 chases the turn velocity as a damped spring, and the blend weights of the
// turn animations follow it (right ones when leaning one way, left ones the other).
void AntQueen::addTurnAnimation()
{
    float x = turnVel * (1.0f / 512.0f);
    if (x > 1.0f)
        x = 1.0f;
    if (x < -1.0f)
        x = -1.0f;
    float v = f3D4 + (x - f3D8) * 0.09f;
    f3D8 += v;
    x = f3D8 + f3D8;
    f3D4 = v - v * 0.96f;
    f3DC = (short)(x * 2177.0f);
    if (x > 0.0f) {
        for (int i = 0; i < animation.count; i++) {
            resourceMap *r = resources;
            AnimData *a = animation.slots[i].anim;
            if (a == r[22].anim || a == r[8].anim)
                animation.slots[i].weightIn = x;
            else if (a == r[23].anim || a == r[9].anim)
                animation.slots[i].weightIn = 0.0f;
        }
    } else {
        for (int i = 0; i < animation.count; i++) {
            resourceMap *r = resources;
            AnimData *a = animation.slots[i].anim;
            if (a == r[22].anim || a == r[8].anim)
                animation.slots[i].weightIn = 0.0f;
            else if (a == r[23].anim || a == r[9].anim)
                animation.slots[i].weightIn = -x;
        }
    }
}

// Takes the lean out of the turn animations' weights.
void AntQueen::subTurnAnimation()
{
    for (int i = 0; i < animation.count; i++) {
        resourceMap *r = resources;
        AnimData *a = animation.slots[i].anim;
        if (a == r[22].anim || a == r[8].anim || a == r[23].anim || a == r[9].anim)
            animation.slots[i].weightInStep = -0.033333333f;
    }
}

extern ParticleDef AntWaveParticle1;

// Every third frame a particle drifts off from a random point within 10 units of the wave.
void AntWave::msg_draw()
{
    if (stunStart % 3 == 0) {
        Point3 at;
        Point3 dir;
        Point3 vel;
        do {
            dir.x = (int)eRand() * 0.0000152587890625f * 2.0f - 1.0f;
            dir.y = (int)eRand() * 0.0000152587890625f * 2.0f - 1.0f;
            dir.z = (int)eRand() * 0.0000152587890625f * 2.0f - 1.0f;
        } while (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z > 1.0f);
        at = dir;
        Point3 *p = &pos;
        Point3 *pv = &vel;
        at.x = at.x * 10.0f + p->x;
        at.y = at.y * 10.0f + p->y;
        at.z = at.z * 10.0f + p->z;
        float z;
        pv->x = (z = 0.0f);
        pv->y = z;
        pv->z = z;
        P_AddParticle(&AntWaveParticle1, &at, pv, z);
    }
}

// Drawn turned back by f3DC, with a big shadow.
void AntQueen::msg_draw()
{
    modelSetShadowScale(2.0f);
    heading -= f3DC;
    draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    heading += f3DC;
    modelResetOptionalParams();
}

void objectAddToRunList(GameObject *o);

// A wave of the owner's: lasts `duration` frames from now, a little wider than its owner.
AntWave::AntWave(GameObject *owner, Point3 pos, short h, int duration) : Creature(pos, h, 0, 10000.0f, 0)
{
    moveSpeed = 100.0f;
    turnSpeed = 0.6f;
    radius = 5.0f;
    f3C0 = stunStart;
    f3C4 = stunStart + duration;
    radius = owner->radius + 10.0f;
    flags |= 1;
    listOnewayLink(&target, LINKS(owner), owner);
    objectAddToRunList(this);
}

// Chases its target (the head of the list at 0x3C8), hurting it once a second when close; goes away after the frame in 0x3C4.
void AntWave::msg_run()
{
    everyFrame(0);
    if (target.first) {
        persue2((GameObject *)target.first->object, 500.0f, 1.0f, 0.0f);
        if (stunStart % 60 == 0) {
            GameObject *t = (GameObject *)target.first->object;
            Point3 *p = &pos;
            Point3 *q = &t->pos;
            float dx = q->x - p->x;
            float dy = q->y - p->y;
            float dz = q->z - p->z;
            if (dx * dx + dy * dy + dz * dz < radius * radius)
                t->msg_hurt(1.0f, this, 0x100);
        }
        if (f3C4 < stunStart)
            delete this;
    } else {
        delete this;
    }
}

// The list is torn down twice: here (if it has a first node), and by its own destructor.
AntWave::~AntWave()
{
    if (target.first)
        listDestroy(&target);
}

void animAddHairy(AnimationState *a, AnimationHeader *h, float f0, float f1, float f2, float f3, float f4, int mode);

// The queen's states; 8 picks a flinch by the side the hit came from, 10 is her death.
void AntQueen::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    switch (newState) {
    case 0:
        f100 = stunStart + eRand() % 0x78;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.3f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        moveSpeed = 140.0f;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[21].anim, 0.3f, 3);
        break;
    case 3:
        if (state != 8 && state != 6 && state != 19) {
            resetRouting();
            moveSpeed = 140.0f;
            animAddHairy(&animation, (AnimationHeader *)resources[21].anim, 0.0f, 0.0f, 0.3333333433f, 1.0f, 0.0f, 0x203);
            animAddHairy(&animation, (AnimationHeader *)resources[22].anim, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0x201);
            animAddHairy(&animation, (AnimationHeader *)resources[23].anim, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0x201);
        }
        flags64 |= 0x10000000;
        break;
    case 5:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[16].anim, 0.1f, 3);
        break;
    case 13:
        f3CC = stunStart + eRand() % 0x78 + 0xB4;
        moveSpeed = 240.0f;
        resetRouting();
        wanderTarget = findEvadeDestination();
        if (state != 14 && state != 15) {
            animAddHairy(&animation, (AnimationHeader *)resources[7].anim, 0.0f, 0.0f, 0.3333333433f, 1.0f, 0.0f, 0x203);
            animAddHairy(&animation, (AnimationHeader *)resources[8].anim, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0x201);
            animAddHairy(&animation, (AnimationHeader *)resources[9].anim, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0x201);
            animAddOneShot(&animation, (AnimationHeader *)resources[20].anim, 0.1f, 0.1f, 8);
        }
        break;
    case 14:
        moveSpeed = 240.0f;
        resetRouting();
        if (state != 13 && state != 15) {
            f3CC = stunStart + eRand() % 180 + 300;
            animAddHairy(&animation, (AnimationHeader *)resources[7].anim, 0.0f, 0.0f, 0.3333333433f, 1.0f, 0.0f, 0x203);
            animAddHairy(&animation, (AnimationHeader *)resources[8].anim, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0x201);
            animAddHairy(&animation, (AnimationHeader *)resources[9].anim, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0x201);
            animAddOneShot(&animation, (AnimationHeader *)resources[20].anim, 0.1f, 0.1f, 8);
        }
        break;
    case 17: {
        float t = 0.1f;
        f3CC = stunStart + eRand() % 180 + 180;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[16].anim, t, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[18].anim, t, t, 8);
        break;
    }
    case 6:
        animAddOneShot(&animation, (AnimationHeader *)resources[3].anim, 0.1f, 0.1f, 8);
        f3C4 = 0;
        break;
    case 19:
        if (enemies.first) {
            GameObject *t = alternateEnemyInZone(0.0f, radius + 40.0f, heading - 0x7FFF, 6000);
            int k = 4;
            if (t) {
                short d = iatan2(t->pos.y - pos.y, t->pos.x - pos.x) - heading + 0x7FFF;
                if (d < -0x7D0)
                    k = 5;
                else if (d > 0x7D0)
                    k = 6;
            }
            animAddOneShot(&animation, (AnimationHeader *)resources[k].anim, 0.1f, 0.1f, 8);
        }
        break;
    case 18: {
        float t = 0.1f;
        f3D0 = stunStart + eRand() % 180 + 180;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[16].anim, t, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[17].anim, t, t, 8);
        f100 = stunStart + eRand() % 60 + 120;
        break;
    }
    case 15:
    case 16:
        animAddOneShot(&animation, (AnimationHeader *)resources[19].anim, 0.1f, 0.1f, 8);
        f3C4 = 0;
        break;
    case 9:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.3f, 3);
        break;
    case 8:
        if ((unsigned short)(state - 13) < 3 || state == 9)
            newState = state;
        else if (state == 6 && (animation.status & 8))
            newState = state;
        else if ((unsigned short)(hurtDir + 0x1FFF) < 0x3FFF)
            animAddOneShot(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 0.1f, 0x10);
        else if ((unsigned short)(hurtDir - 0x2001) < 0x3FFF)
            animAddOneShot(&animation, (AnimationHeader *)resources[13].anim, 0.1f, 0.1f, 0x10);
        else if (hurtDir < -0x2000) {
            if (hurtDir >= -0x5FFF)
                animAddOneShot(&animation, (AnimationHeader *)resources[12].anim, 0.1f, 0.1f, 0x10);
            else
                animAddOneShot(&animation, (AnimationHeader *)resources[11].anim, 0.1f, 0.1f, 0x10);
        } else
            animAddOneShot(&animation, (AnimationHeader *)resources[11].anim, 0.1f, 0.1f, 0x10);
        break;
    case 10:
        dropTreasure(pos, heading, 36.0f, 2.0f, 5.0f, 1.0f, 5.0f, 1.0f, 0);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[24].anim, 0.3999999762f, 0x16);
        if (!animGetAnimComponent(&animation, (AnimationHeader *)resources[7].anim))
            animAddOneShot(&animation, (AnimationHeader *)resources[20].anim, 0.1f, 0.1f, 8);
        death();
        break;
    }
    state = newState;
}
