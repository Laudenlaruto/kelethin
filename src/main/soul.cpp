// Unit main/Soul.
#include "soul.h"
#include "demon.h"
#include "math3d.h"

extern char levelName[];
extern "C" int strcasecmp(const char *a, const char *b);
extern GameObject::resourceMap soulResourceMap[];
void objectAddToRunList(GameObject *o);

Soul::Soul(Point3 pos, short h, char **tags, Minion *minion) : Creature(pos, h, soulResourceMap, 10.0f, tags)
{
    c28 = 0x1E;
    radius = 15.0f;
    createdFrame = frameNm;
    charmTimer = -1;
    flags64 |= 0x200080000LL;
    flags64 |= 0x4800000;
    moveSpeed = 0;
    turnSpeed = 1.2f;
    damageTaken = 0;
    active = 0;
    state = 0;
    f100 = 0;
    resist[0] = 1.0f;
    resist[1] = 1.0f;
    resist[4] = 1.0f;
    resist[2] = 1.0f;
    resist[3] = 1.0f;
    setParameters(3.4f, 1.2f, 1.0f, 1.0f, 1.0f, 1);
    animInitState(&animation);
    if (minion) {
        flags |= 9;
        listOnewayLink(&owner, LINKS(minion), minion);
        animAdd(&animation, (AnimationHeader *)resources[13].anim, 1);
    } else if (strcasecmp(levelName + 0x51, "airhub") == 0) {
        animAdd(&animation, (AnimationHeader *)resources[6].anim, 1);
        setState(0x18);
    } else {
        animAdd(&animation, (AnimationHeader *)resources[7].anim, 1);
    }
    active = 1;
    objectAddToRunList(this);
    setAnimEventFlags(0xB, 0.7f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    finishConstruction();
}

// Whether a Demon that is not flagged 8 stands within 300 units.
int Soul::demonNear()
{
    GameObject *list[128];
    Point3 lo, hi;
    Point3 *plo = &lo, *phi = &hi;
    float lx = pos.x - 300.0f;
    float ly = pos.y - 300.0f;
    float lz = pos.z - 300.0f;
    plo->x = lx;
    lo.y = ly;
    lo.z = lz;
    float hx = pos.x + 300.0f;
    float hy = pos.y + 300.0f;
    float hz = pos.z + 300.0f;
    phi->x = hx;
    hi.y = hy;
    hi.z = hz;
    objectFindInBox(lo, hi, list, 128);
    for (int i = 0; list[i]; i++) {
        if (typeid(*list[i]) == typeid(Demon) && !(list[i]->flags & 8))
            return 1;
    }
    return 0;
}

_drawRecord *modelGetAttachmentMatrix(_modelHeader *m, AnimationState *a, int index, Matrix34 *out, float scale);
void matRot(Matrix34 *m, int axis, short angle);
// Carried by a minion it is drawn on the minion's attachment point; in state 0x11 it is drawn turned over.
void Soul::msg_draw()
{
    if (owner.first) {
        Matrix34 m1, m2;
        ((Minion *)owner.first->object)->getSoulAttachMatrix(&m1);
        modelGetAttachmentMatrix((_modelHeader *)resources[3].anim, &animation, 0, &m2, 1.0f);
        matInvert(&m2, &m2);
        matMul(&m1, &m2, &m1);
        Point3 at;
        Point3 *pat = &at;
        pat->x = pos.x;
        at.y = pos.y;
        at.z = pos.z + height * 0.5f;
        _drawRecord *rec = modelDrawShadow((_modelHeader *)resources[3].anim, 1, &m1, &animation, 0);
        modelDraw((_modelHeader *)resources[3].anim, (_texture *)resources[4].anim, 1, at, &m1, &animation,
                  activeChunks, rec, 0);
    } else if (state == 0x11) {
        Point3 at;
        Matrix34 m3;
        Point3 *pat = &at;
        pat->x = pos.x;
        at.y = pos.y;
        at.z = pos.z + height * 0.5f;
        matMakeTransYawScale(&m3, pos, (short)(heading + 0x5F40), speedScale);
        matRot(&m3, 0, 0x4FA0);
        _drawRecord *rec = modelDrawShadow((_modelHeader *)resources[3].anim, 1, &m3, &animation, 0);
        modelDraw((_modelHeader *)resources[3].anim, (_texture *)resources[4].anim, 1, at, &m3, &animation,
                  activeChunks, rec, 0);
    } else {
        draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    }
}

extern ParticleDef soulParticle;

#include "vec.h"

// Only a Demon hurts it; every hit sprays up to 6 particles from random points of its model.
// NONMATCHING: 48/166 identical, same size. Retail keeps vel.z as a store/load/multiply and only uses $f20-$f22;
// ours folds the zero into a constant register ($f22/$f23) and shifts the register allocation.
void Soul::msg_hurt(float damage, GameObject *from, int kind)
{
    if (typeid(*from) == typeid(Demon)) {
        Creature::msg_hurt(damage, from, kind);
        int count = modelGetNmShadowPoints(getModel());
        for (int i = 0; count && i < 6; i++) {
            Point3 p;
            float f;
            modelGetShadowPos(getModel(), &animation, pos, heading - 0x4000, (int)eRand() % count, &p, &f, 0,
                              speedScale);
            Point3 vel;
            Point3 r;
            do {
                r.x = (float)(int)eRand() / 65536.0f * 2.0f - 1.0f;
                r.y = (float)(int)eRand() / 65536.0f * 2.0f - 1.0f;
                r.z = (float)(int)eRand() / 65536.0f * 2.0f - 1.0f;
            } while (r.x * r.x + r.y * r.y + r.z * r.z > 1.0f);
            vel = r;
            vel.z = 0.0f;
            vel *= 15.0f;
            P_AddParticle(&soulParticle, &p, &vel, 0.0f);
        }
    }
}

void animAddTransitionTo(AnimationState *a, AnimationHeader *h, float t, int mode);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void animGlobalSync(AnimationState *a);

// States: 0/14 idle, 1 wander, 8 toggles 0xE/0xF, 17 lets go of its carrier, 23 bursts into particles and is deleted.
// In the "airhub" level it always goes to state 0x18; a carried soul only accepts 0x10-0x16, and 0x11 is final.
void Soul::setState(int newState)
{
    if (strcasecmp(levelName + 0x51, "airhub") == 0)
        newState = 0x18;
    if (setStateProcessing(&newState))
        return;
    if (owner.first) {
        if ((unsigned)(newState - 0x10) >= 7) {
            newState = state;
            return;
        }
    }
    if (state == 0x11) {
        newState = state;
        return;
    }
    switch (newState) {
    case 0:
        f100 = stunStart + (unsigned)eRand() % 0x78 + 0x3C;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.3f, 3);
        break;
    case 14:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[8].anim, 0.3f, 3);
        f100 = stunStart + (unsigned)eRand() % 0x78;
        break;
    case 15:
        if (state != 0xE) {
            newState = state;
            break;
        }
        animAddOneShot(&animation, (AnimationHeader *)resources[5].anim, 0.1f, 0.1f, 0x10);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[9].anim, 0.3f, 0x803);
        animGlobalSync(&animation);
        f100 = stunStart + (unsigned)eRand() % 0x78 + 0x12C;
        break;
    case 5:
    case 13:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, 0.3f, 3);
        break;
    case 8:
        if (state == 0xE)
            setState(0xF);
        else
            setState(0xE);
        break;
    case 9:
        newState = state;
        break;
    case 24:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[18].anim, 0.1f, 6);
        f100 = stunStart + 0x12C;
        flags |= 9;
        break;
    case 10:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[17].anim, 0.1f, 6);
        f100 = stunStart + 0xB4;
        flags |= 0x4000;
        death();
        break;
    case 16:
        animAddOneShot(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 0.1f, 8);
        break;
    case 17: {
        ListHead *link = &owner;
        listDestroy(link);
        link->first = 0;
        f100 = stunStart + 0xF0;
        break;
    }
    case 18:
        animAddOneShot(&animation, (AnimationHeader *)resources[14].anim, 0.1f, 0.1f, 0xC);
        break;
    case 19:
        animAddOneShot(&animation, (AnimationHeader *)resources[11].anim, 0.5f, 0.5f, 8);
        break;
    case 20:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[13].anim, 0.1f, 3);
        break;
    case 21:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.3f, 3);
        break;
    case 22:
        animAddOneShot(&animation, (AnimationHeader *)resources[16].anim, 0.1f, 0.1f, 8);
        break;
    case 23: {
        int count = modelGetNmShadowPoints(getModel());
        for (int i = 0; i < count; i++) {
            Point3 p;
            float f;
            modelGetShadowPos(getModel(), &animation, Point3(0.0f, 0.0f, 0.0f), -0x4000, i, &p, &f, 0, speedScale);
            if (owner.first) {
                Matrix34 m1, m2;
                ((Minion *)owner.first->object)->getSoulAttachMatrix(&m1);
                modelGetAttachmentMatrix((_modelHeader *)resources[3].anim, &animation, 0, &m2, 1.0f);
                matInvert(&m2, &m2);
                matMul(&m1, &m2, &m1);
                matTransform(&p, &m1, &p);
            }
            for (int j = 0; j < 2; j++) {
                Point3 vel;
                Point3 r;
                do {
                    r.x = (float)(int)eRand() / 65536.0f * 2.0f - 1.0f;
                    r.y = (float)(int)eRand() / 65536.0f * 2.0f - 1.0f;
                    r.z = (float)(int)eRand() / 65536.0f * 2.0f - 1.0f;
                } while (r.x * r.x + r.y * r.y + r.z * r.z > 1.0f);
                vel = r;
                vel.z = 0.0f;
                vel *= 15.0f;
                P_AddParticle(&soulParticle, &p, &vel, 0.0f);
            }
        }
        flags |= 0x4002;
        objectAddToDeleteList(this);
        break;
    }
    }
    state = newState;
}

// On trigger 0 it goes to state 10 with its processing flag cleared for the change.
void Soul::msg_trigger(int id)
{
    if (id != 0)
        return;
    char saved = processing;
    processing = 0;
    setState(10);
    processing = saved;
}

// Nothing is saved (or loaded, below) in the "airhub" level; returns the number of bytes used.
int Soul::msg_save(char *buf)
{
    char *start = buf;
    if (strcasecmp(levelName + 0x51, "airhub") != 0)
        buf += Creature::msg_save(buf);
    return buf - start;
}

int Soul::msg_load(char *buf)
{
    char *start = buf;
    if (strcasecmp(levelName + 0x51, "airhub") != 0)
        buf += Creature::msg_load(buf);
    return buf - start;
}
