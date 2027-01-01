// Unit main/MummyKing.
#include "creature.h"
#include "monsters.h"
#include "list.h"

extern int frameNm;
int P_CreateParticleSystem();
void P_DeleteParticleSystem(int id);
void objectAddToRunList(GameObject *o);
void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void animGlobalSync(AnimationState *a);

// The timers the king's states set (kept out of creature.h, see above).
struct MummyKingTimers {
    char padCreature[0x450];
    int f450;                   // 0x450
    char pad454[0x468 - 0x454];
    int f468;                   // 0x468
    int f46C;                   // 0x46C
    char pad470[0x480 - 0x470];
    int f480;                   // 0x480
    int f484;                   // 0x484
    char f488;                  // 0x488
};

#define KING_RES(n) ((AnimationHeader *)resources[n].anim)

// Placed above the DustDevil constructor on purpose: retail calls it out of line from state 17, so it was not yet defined inline here.
void MummyKing::setState(int newState)
{
#ifdef FAYDARK_PC
    MummyKing *t = this;
#else
    MummyKingTimers *t = (MummyKingTimers *)this;
#endif
    if (setStateProcessing(&newState))
        return;
    flags64 &= ~0x200LL;
    switch (newState) {
    case 0:
        f100 = stunStart + eRand() % 0x78;
        animAddTransitionTo(&animation, KING_RES(8), 0.1f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        f100 = stunStart + eRand() % 0x78 + 0x12C;
        animAddTransitionTo(&animation, KING_RES(13), 0.1f, 0x803);
        animGlobalSync(&animation);
        break;
    case 3:
        resetRouting();
        if (state != 3 && state != 6 && state != 0xD && state != 0xF && state != 8) {
            animAddTransitionTo(&animation, KING_RES(13), 0.1f, 0x803);
            animGlobalSync(&animation);
        }
        break;
    case 6:
        animAddOneShot(&animation, KING_RES(3), 0.1f, 0.1f, 0x808);
        break;
    case 13:
        t->f488 = eRand() & 1;
        animAddOneShot(&animation, KING_RES(4), 0.1f, 0.1f, 0x808);
        break;
    case 14:
        animAddTransitionTo(&animation, KING_RES(11), 0.1f, 3);
        f100 = stunStart + 0x78;
        flags64 |= 0x200;
        break;
    case 15:
        t->f46C = stunStart + 0x12C;
        animAddOneShot(&animation, KING_RES(10), 0.1f, 0.1f, 0x808);
        break;
    case 16:
        t->f450 = stunStart + 0x258;
        f100 = stunStart;
        flags64 |= 0x200;
        t->f468 = 0;
        animAddTransitionTo(&animation, KING_RES(12), 0.1f, 3);
        break;
    case 17:
        t->f480 = stunStart + 0x258;
        animAddTransitionTo(&animation, KING_RES(11), 0.1f, 3);
        new (blockAlloc(0x58)) DustDevil(pos);
        t->f484 = 0;
        f100 = stunStart;
        flags64 |= 0x200;
        break;
    case 8:
        if ((state == 6 && (animation.status & 8)) || state == 9 || state == 0x11)
            newState = state;
        else
            animAddOneShot(&animation, KING_RES(7), 0.1f, 0.1f, 0x10);
        break;
    case 9:
        if (state == 0x11)
            newState = state;
        else
            animAddTransitionTo(&animation, KING_RES(8), 0.1f, 3);
        break;
    case 5:
        animAddTransitionTo(&animation, KING_RES(8), 0.1f, 3);
        break;
    case 10:
        dropTreasure(pos, heading, 36.0f, 2.0f, 1.6f, 0.6f, 1.4f, 0.25f, "mummytongue");
        animAddTransitionTo(&animation, KING_RES(5), 0.1f, 6);
        death();
        break;
    }
    state = newState;
}

// Starts its particle system and waits 60 frames.
KEPT inline DustDevil::DustDevil(Point3 pos) : GameObject(pos, 0, 0)
{
    flags |= 9;
    particles = P_CreateParticleSystem();
    startFrame = frameNm + 0x3C;
    f4C = 0;
    objectAddToRunList(this);
}

__listNode *listOnewayLink(ListHead *a, ListHead *b, void *obj);

// 48/57 aligned (DustDevil::DustDevil inlines as in retail): retail keeps `who` in s1 and `tag` in s2 (ours swapped) and takes
// &owner before the vtable store.
// Spawns a mummy once its DustDevil's wait is over, and ends when the mummy dies or `who` does.
SpawnMummy::SpawnMummy(Point3 pos, char *tag, GameObject *who) : DustDevil(pos)
{
    f58 = tag;
    listOnewayLink(&owner, LINKS(who), who);
    spawned = 0;
}

extern GameObject::resourceMap mummykingResourceMap[];
void objectAddToSlowRunList(GameObject *o);

// The king's state after the Creature part, not in creature.h yet: the constructor overlays it.
struct MummyKingData {
    char padCreature[0x3C0];
    int weapon;                 // 0x3C0
    char pad3C4[0x408 - 0x3C4];
    struct Small {
        char pad[0x10];
        short s[8];             // 0x418
        char b0, b1;            // 0x428
    } small;                    // 0x408
    char pad42A[0x42C - 0x42A];
    struct Slot { short v; char pad[6]; } slots[4];   // 0x42C
    char pad44C[0x454 - 0x44C];
    int cA[4];                  // 0x454
    int f464;
    char pad468[0x470 - 0x468];
    int cB[4];                  // 0x470
};

// Placed from the level; the per-player counters and the slots after 0x408 start cleared.
MummyKing::MummyKing(Point3 pos, short heading, char **tags) : Creature(pos, heading, mummykingResourceMap, 10.0f, tags)
{
    c28 = 0x32;
    turnSpeed = 1.2f;
    c29 = 0x32;
    radius = 25.0f;
    createdFrame = frameNm;
    flags64 |= 0x820010000LL;
    resist[0] = (-0.2f);
    resist[3] = 0.7f;
    resist[2] = 0.6f;
    speedScale = 1.0f;
    weapon = 0xE;
    resist[4] = 0.3f;
    moveSpeed = 0;
    damageTaken = 0;
    active = 0;
    state = 0;
    f100 = 0;
    f46C = 0;
    f450 = 0;
    setParameters(34.0f, 1.4f, 2.5f, 4.2f, 10.5f, 1);
    setAnimEventFlags(3, 0.3f, 1, 0.9f, 1, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(4, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0xA, 0.8f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(5, 0.1f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[8].anim, 1);
    objectAddToSlowRunList(this);
}

void matMakeTrans(Matrix34 *m, Point3 at);
void matRot(Matrix34 *m, int axis, short ang);
void P_OpenParticleSystem(int id);
void P_CloseParticleSystem(int id);
void P_SetParticleSystemMatrix(int id, Matrix34 *m);
extern ParticleDef fxDust;

// While it waits, its sand grows in strength and a whirl of dust is drawn at its place, a ring of particles per unit of height.
void DustDevil::msg_run()
{
    if (frameNm < startFrame) {
        if (f4C < 96.0f)
            f4C += 2.0f;
        P_OpenParticleSystem(particles);
        Matrix34 m;
        matMakeTrans(&m, Point3(pos.x, pos.y, pos.z));
        matRot(&m, 2, (short)(frameNm << 12));
        P_SetParticleSystemMatrix(particles, &m);
        for (int i = 0; i < (int)height * 2; i++) {
            Point3 start;
            start.z = (int)eRand() * 0.0000152587890625f * f4C;
            short ang = eRand();
            float radius = (int)eRand() * 0.0000152587890625f * (start.z * 0.25f + 16.0f);
            start.x = icos(ang) * radius;
            start.y = isin(ang) * radius;
            Point3 dir;
            Point3 *d = &dir;
            do {
                d->x = (int)eRand() * 0.0000152587890625f * 2.0f - 1.0f;
                d->y = (int)eRand() * 0.0000152587890625f * 2.0f - 1.0f;
                d->z = (int)eRand() * 0.0000152587890625f * 2.0f - 1.0f;
            } while (d->x * d->x + d->y * d->y + d->z * d->z > 1.0f);
            dir.x *= 10.45f;
            dir.y *= 10.45f;
            dir.z *= 10.45f;
            P_AddParticle(&fxDust, &start, &dir, 0.0f);
        }
        P_CloseParticleSystem(particles);
    }
}

// Whether the king may spawn a snake: not once the int at 0x46C reaches stunStart, then while one of the
// per-player ints at 0x470 is still 0.
int MummyKing::bSpawnSnake()
{
    if (f46C >= stunStart)
        return 0;
    for (int i = 0; i < nmPlayers; i++) {
        if (!f470[i].first)
            return 1;
    }
    return 0;
}

// Whether the king may spawn a mummy: while one of the per-player ints at 0x454 is still 0, else if the int at 0x464 is.
int MummyKing::bSpawnMummy()
{
    for (int i = 0; i < nmPlayers; i++) {
        if (!f454[i].first)
            return 1;
    }
    return !f464.first;
}

void modelDrawAttachment(_modelHeader *m, _texture *tex, int a, _modelHeader *parent, _drawRecord *rec, unsigned long hide, int b,
                         int lod);

// Draws it, then the attachment.
void MummyKing::msg_draw()
{
    _drawRecord *rec = draw((_modelHeader *)resources[1].anim, (_texture *)resources[2].anim, 0);
    int attachment = weapon;    // the resource index of the attachment, its texture follows
    if (attachment)
        modelDrawAttachment((_modelHeader *)resources[attachment].anim, (_texture *)resources[attachment + 1].anim, 0,
                            (_modelHeader *)resources[1].anim, rec, -1, -1, 0);
}

extern int bossMeterCurrent;          // the boss's health, as the boss meter shows it
extern char bossMeterName[];            // the text key of the boss's name
extern "C" char *strcpy(char *dst, const char *src);

void soundResetStream(int stream);
void soundStartMusic(char *name, int flags);
void fxWeaponToSparkles(_modelHeader *holder, _modelHeader *weapon, AnimationState *anim, Point3 at, short heading, float scale,
                        float unused, int attach);
void fxWeaponToDust(_modelHeader *holder, _modelHeader *weapon, AnimationState *anim, Point3 at, short heading, float scale,
                    float unused, int attach);

// Trigger 1 puts it on the boss meter and starts its music; trigger 0 turns its weapon to dust, or when it has none gives it
// one in a burst of sparkles.
void MummyKing::msg_trigger(int id)
{
    if (id == 1) {
        flags64 &= ~0x4000000LL;
        flags &= ~0x1000000;
        strcpy(bossMeterName, "MummyKing");
        bossMeterCurrent = (int)hitPoints;
        soundResetStream(0);
        soundStartMusic("mx_boss_act3_mumking_l.vag", 0x103);
    } else if (id == 0) {
        if (weapon) {
            fxWeaponToDust((_modelHeader *)resources[1].anim, (_modelHeader *)resources[14].anim, &animation, pos, heading,
                           speedScale, 0.0f, 0);
            weapon = 0;
        } else {
            weapon = 0xE;
            fxWeaponToSparkles((_modelHeader *)resources[1].anim, (_modelHeader *)resources[14].anim, &animation, pos, heading,
                               speedScale, 0.0f, 0);
        }
    }
}

// Unless bit 26 of its flags is set, the meter follows its hit points.
void MummyKing::msg_hurt(float damage, GameObject *from, int kind)
{
    if ((flags64 & 0x4000000) == 0) {
        Creature::msg_hurt(damage, from, kind);
        strcpy(bossMeterName, "MummyKing");
        bossMeterCurrent = (int)hitPoints;
    }
}

// Once its frame has come it conjures a mummy and links it; the mummy is told to change state (10) when the
// owner is gone or dying, and the spell ends when the mummy is gone.
void SpawnMummy::msg_run()
{
    if (startFrame < frameNm && spawned == 0) {
        Mummy *m = new (blockAlloc(0x468)) Mummy(pos, (short)eRand(), 0, f58);
        if (m) {
            listOnewayLink(&children, LINKS(m), m);
            m->flags64 |= 0x1000000;
        }
        spawned = 1;
    }
    if (owner.first == 0 || (((GameObject *)owner.first->object)->flags & 8)) {
        if (children.first)
            ((Creature *)children.first->object)->setState(10);
    }
    if (spawned && !children.first)
        objectAddToDeleteList(this);
    DustDevil::msg_run();
}
