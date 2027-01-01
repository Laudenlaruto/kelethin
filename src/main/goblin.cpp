// Unit main/Goblin.
#include "../ptrint.h"
#include "monsters.h"
#include "insphere.h"
#include "gameobject.h"    // Container
#include "animationstate.h"
#include "fx.h"
#include "attribute.h"
#include "vec.h"

extern GameObject::resourceMap goblinWeaponResourceMap[];    // the weapon and shield models of the goblins

void modelDrawAttachment(_modelHeader *m, _texture *tex, int a, _modelHeader *parent, _drawRecord *rec, unsigned long hide, int b,
                         int lod);

// Goblin::msg_draw is in goblindraw.cpp: here its code changed with new names in creature.h.

extern GameObject::resourceMap goblinResourceMap[];
int strticmp(const char *a, const char *b);
void objectAddToSlowRunList(GameObject *o);
void *memset(void *p, int c, __SIZE_TYPE__ n);

// The kind is picked at random (0 to 4, not 3) and then by name; each kind gets its armour flags (fF4 is chunkSet),
// its shield (f3E0), and an optional variant in fD0. Then its weapon, its type, its animation and its event flags.
Goblin::Goblin(Point3 at, short h, char **tags, char *kind)
    : Creature(at, h, goblinResourceMap, (float)(int)(eRand() % 14 + 4), tags), f3D8(0)
{
    if ((ptrint)goblinWeaponResourceMap[0].anim != resourceFrame) {
        for (int i = 1; goblinWeaponResourceMap[i].id; i++)
            goblinWeaponResourceMap[i].anim = (AnimData *)lumpFindResource((char *)goblinWeaponResourceMap[0].id, (char *)goblinWeaponResourceMap[i].id);
        goblinWeaponResourceMap[0].anim = (AnimData *)(ptrint)resourceFrame;
    }
    c28 = 0x28;
    moveSpeed = 60.0f;
    turnSpeed = 1.2f;
    radius = 18.0f;
    createdFrame = frameNm;
    flags64 |= 0x40000LL;
    active = 0;
    state = 0;
    f3D0 = 0;
    f470 = 0;
    f474 = 0;
    f3CC = (unsigned short)(eRand() % 5);
    if (f3CC == 3)
        f3CC = 0;
    if (!strticmp(kind, "goblinrecruit"))
        f3CC = 0;
    else if (!strticmp(kind, "goblinsoldier"))
        f3CC = 1;
    else if (!strticmp(kind, "goblinleader1"))
        f3CC = 3;
    else if (!strticmp(kind, "goblinleader"))
        f3CC = 2;
    else if (!strticmp(kind, "goblinarcher"))
        f3CC = 4;
    else if (!strticmp(kind, "goblinshaman"))
        f3CC = 5;
    f3E0 = 0;
    f3DC = 0;
    *(int *)&fD0 = 0;
    chunkSet = 0;
    unsigned r = eRand();
    int type = f3CC;
    if (type == 0) {
        if (r & 1)
            chunkSet |= 1 << (eRand() % 3 + 5);
        if (r & 2)
            chunkSet |= 2;
    } else if (type == 1) {
        if (r & 1)
            f3E0 = 4;
        chunkSet |= type << (eRand() % 3 + 5);
        chunkSet |= 2;
        if (r & 2)
            chunkSet |= 4;
        if (r & 4)
            chunkSet |= 8;
        if ((float)(int)eRand() * (1.0f / 65536.0f) < 0.1f)
            *(int *)&fD0 = (eRand() & 1) + 1;
    } else if (type == 3 || (type == 2 && (type = 3))) {
        f3E0 = 4;
        chunkSet |= (1 << ((eRand() & 1) + 8)) | 0x1F;
        if ((float)(int)eRand() * (1.0f / 65536.0f) < 0.1f)
            *(int *)&fD0 = (eRand() & 3) + 1;
    } else if (type == 4) {
        chunkSet |= 0x4000;
        if ((float)(int)eRand() * (1.0f / 65536.0f) < 0.1f)
            *(int *)&fD0 = eRand() % 3 + 1;
    } else if (type == 5) {
        chunkSet |= 0x10002;
    }
    setWeapons();
    initType(0);
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[13].anim, 1);
    objectAddToSlowRunList(this);
    setAnimEventFlags(3, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(4, 0.3f, 2, 0.6f, 2, 1.0f, 1, 0.0f, 0);
    setAnimEventFlags(6, 0.6f, 1, 1.1f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x10, 1.5f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(8, 1.0f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(8, 1.0f, 1, 1.0f, 2, 0.0f, 0, 0.0f, 0);
    memset(&fxState, 0, 0x40);
    finishConstruction();
}

// Picks its weapon (f3DC) from its kind (f3CC): a random one of 5 to 7 for most kinds, 3 for kind 4, 2 for kind 5.
void Goblin::setWeapons()
{
    int kind = f3CC;
    if (kind == 0) {
        f3DC = eRand() % 3 + 5;
    } else if (kind == 1) {
        f3DC = eRand() % 3 + 5;
    } else if (kind == 3) {
        f3DC = (unsigned short)(eRand() % kind) + 5;
    } else if (kind == 2) {
        f3DC = eRand() % 3 + 5;
    } else if (kind == 4) {
        f3DC = 3;
    } else if (kind == 5) {
        f3DC = 2;
    }
}

void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);

// Touching the world in state 8 plays the animation of resource 0x15 once, unless one has just finished (status bit 0x20).
void Goblin::msg_collisionWorld(Point3 where)
{
    if (state == 8 && !(((AnimationState *)&animation)->status & 0x20))
        animAddOneShot((AnimationState *)&animation, (AnimationHeader *)resources[0x15].anim, 0.1f, 0.1f, 0x20);
}

// In its state 8, without the 0x20 one-shot playing: plays that one-shot and hurts every Container it touches.
void Goblin::msg_moveCollision(GameObject **others)
{
    if (state == 8 && !(((AnimationState *)&animation)->status & 0x20)) {
        animAddOneShot((AnimationState *)&animation, (AnimationHeader *)resources[0x15].anim, 0.1f, 0.1f, 0x20);
        for (int i = 0; others[i]; i++)
            if (typeid(*others[i]) == typeid(Container))
                others[i]->msg_hurt(1.0f, this, 1);
    }
}

// Saves what the goblin keeps beyond the creature: f3CC, f3DC, f3E0 and fD0.
int Goblin::msg_save(char *buf)
{
    char *start = buf;
    buf += Creature::msg_save(buf);
    *(int *)buf = f3CC;
    buf += 4;
    *(int *)buf = f3DC;
    buf += 4;
    *(int *)buf = f3E0;
    buf += 4;
    *(int *)buf = *(int *)&fD0;
    buf += 4;
    return buf - start;
}

// Reads them back and sets its type again; a goblin in state 10 comes back with f3E4 cleared.
int Goblin::msg_load(char *buf)
{
    char *start = buf;
    buf += Creature::msg_load(buf);
    buf += 4;
    f3CC = *(int *)(buf - 4);
    buf += 4;
    f3DC = *(int *)(buf - 4);
    buf += 4;
    int t = *(int *)(buf - 4);
    buf += 4;
    f3E0 = t;
    *(int *)&fD0 = *(int *)(buf - 4);
    initType(1);
    if (state == 10)
        f3E4 = 0;
    return buf - start;
}


// Unless it is busy with a state change: another goblin calling an alert (kind 0) sends a goblin still idle or wandering
// (state 0 or 1) to where; with its shield up (f3E0), a goblin walking or running (state 3 or 5) turns to fight (state 15)
// at an alert of kind 2 from within about 55 degrees of the way it faces.
void Goblin::msg_alert(int kind, float radius, Point3 where, GameObject *who)
{
    if (processing)
        return;
    if (kind == 0) {
        if (who && typeid(*who) == typeid(Goblin) && (unsigned short)state < 2) {
            setState(2);
            wanderTarget = where;
        }
    } else if (kind == 2) {
        if (f3E0 != 0) {
            if (who) {
                if (state == 3 || state == 5) {
                    int r = iatan2(who->pos.y - pos.y, who->pos.x - pos.x);
                    if ((unsigned)(r - heading + 0x270F) < 0x4E1F)
                        setState(15);
                }
            }
        }
    }
}

void matMakeTransYaw(Matrix34 *m, Point3 pos, short yaw);
void matRot(Matrix34 *m, int axis, short angle);

// Draws the spinning boulder.
void SnowballSpell::msg_draw()
{
    Matrix34 mat;
    matMakeTransYaw(&mat, pos, heading);
    matRot(&mat, 0, roll);
    _modelHeader *model = (_modelHeader *)lumpFindResource("fx.lmp", "boulder.vif");
    _texture *tex = (_texture *)lumpFindResource("fx.lmp", "boulder.tex");
    modelDraw(model, tex, 3, pos, &mat, 0, -1, 0, 0);
}

void *blockAlloc(int size);
void modelGetCharAttachmentPos(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Point3 *pos, Point3 *dir,
                               float scale);

void animGlobalSync(AnimationState *a);
void objectAddToRunList(GameObject *o);

// The goblin's states: 0 and 9 idle, 1 wander, 2 and 14 walk, 3 and 4 run, 5 and 13 transitions, 6 attack, 8 hurt,
// 10 dying (drops its weapons, treasure and perhaps arrows), 15 stunned, 16 spawning.
// `ra` is a debug macro's copy of the return address (tools/fakematch_exceptions.txt).
void Goblin::setState(int newState)
{
    int ra;
#ifndef FAYDARK_PC              // PC64: the caller's address, which nothing uses
    asm volatile("move %0, $31" : "=r"(ra));
#endif
    if (setStateProcessing(&newState))
        return;
    flags64 &= ~0x200LL;
    switch (newState) {
    case 16:
        flags &= ~9;
        setWeapons();
        initType(0);
        objectAddToRunList(this);
        flags64 |= 0x100000000LL;
        glow.r = newState = 0;
        glow.a = 0x32;
        glow.g2 = glow.g = 0x80;
        glow.b2 = glow.b = 0xFF;
        glow.pad = 0x96;
        glow.r2 = 0;
        // fall through
    case 0:
        f100 = stunStart + eRand() % 0x3C + 0x78;
        if (f3CC == 4)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.3f, 3);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[13].anim, 0.3f, 3);
        break;
    case 1: {
        resetRouting();
        wanderTarget = getSmartRandomDestination(300);
        moveSpeed = 60.0f;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[17].anim, 0.3f, 3);
        animGlobalSync(&animation);
        break;
    }
    case 2:
        resetRouting();
        moveSpeed = 150.0f;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[14].anim, 0.3f, 3);
        animGlobalSync(&animation);
        break;
    case 14:
        resetRouting();
        animAddTransitionTo(&animation, (AnimationHeader *)resources[14].anim, 0.3f, 3);
        moveSpeed = 150.0f;
        f100 = stunStart + 0x3C;
        animGlobalSync(&animation);
        break;
    case 3:
        resetRouting();
        moveSpeed = 60.0f;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[17].anim, 0.3f, 3);
        animGlobalSync(&animation);
        break;
    case 4:
        moveSpeed = 150.0f;
        animAddTransitionTo(&animation, (AnimationHeader *)resources[14].anim, 0.3f, 3);
        if (state == 3)
            f100 = stunStart + eRand() % 0x78 + 0x28;
        animGlobalSync(&animation);
        break;
    case 13:
        if (f3CC == 5)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.1f, 3);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[12].anim, 0.1f, 3);
        f100 = stunStart + eRand() % 0xF0 + 0xF0;
        break;
    case 5:
        if (f3CC == 5)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.1f, 3);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[12].anim, 0.1f, 3);
        break;
    case 15:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[18].anim, 0.1f, 3);
        f100 = stunStart + 0x78;
        flags64 |= 0x200LL;
        break;
    case 6:
        if (f3CC == 4) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.1f, 3);
            animAddOneShot(&animation, (AnimationHeader *)resources[6].anim, 0.1f, 0.1f, 8);
        } else if (f3CC == 5) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.1f, 3);
            animAddOneShot(&animation, (AnimationHeader *)resources[16].anim, 0.1f, 0.1f, 8);
        } else {
            if (f3E0)
                f3D4 = 1;
            if ((eRand() & 3) == 0)
                f3D4 = 0;
            if (f3D4)
                animAddTransitionTo(&animation, (AnimationHeader *)resources[18].anim, 0.1f, 3);
            else
                animAddTransitionTo(&animation, (AnimationHeader *)resources[12].anim, 0.1f, 3);
            if (f3CC == 0) {
                animAddOneShot(&animation, (AnimationHeader *)resources[3].anim, 0.1f, 0.1f, 8);
            } else if ((unsigned)(f3CC - 1) < 3) {
                animAddOneShot(&animation, (AnimationHeader *)resources[3 + (eRand() & 1)].anim, 0.1f, 0.1f, 8);
            }
        }
        if (f3E0)
            f100 = eRand() % 0x3C + 0x14;
        else
            f100 = eRand() % 0x14;
        break;
    case 9:
        if (f3CC == 4)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[7].anim, 0.3f, 3);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[13].anim, 0.3f, 3);
        break;
    case 8:
        if (state == 9 || (state == 6 && (animation.status & 8))) {
            newState = state;
        } else if (hurtFlags & 0x3C0000) {
            short d = hurtDir - heading;
            if (d < -0x688F || d >= 0x6890) {
                animAddOneShot(&animation, (AnimationHeader *)resources[20].anim, 0.1f, 0.1f, 0x810);
            }
        } else if (flags64 & 0x200) {
            animAddOneShot(&animation, (AnimationHeader *)resources[19].anim, 0.1f, 0.1f, 0x10);
        } else {
            animAddOneShot(&animation, (AnimationHeader *)resources[9 + eRand() % 3].anim, 0.1f, 0.1f, 0x10);
        }
        break;
    case 10: {
        if (!findTagInt("dead", 0)) {
            GameObject *found[0x80];
            Point3 p = pos;
            Point3 lo(p.x - 96.0f, p.y - 96.0f, p.z - 96.0f);
            Point3 hi(p.x + 96.0f, p.y + 96.0f, p.z + 96.0f);
            int n = 0;
            objectFindInBox(lo, hi, found, 0x80);
            for (int i = 0; found[i]; i++)
                if ((found[i]->flags & 0x68) == 0x28)
                    n++;
            if (n >= 3)
                f470 = 1;
        }
        if (!(flags & 2)) {
            flags &= ~1;
            dropItem(1);
            dropItem(2);
        }
        if (findTagInt("dead", 0))
            flags |= 1;
        if (hurtFlags & 0x3C0000)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[8].anim, 0.3f, 6);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[8].anim, 0.3f, 6);
        if (!(flags64 & 0x100000000LL)) {
            dropTreasure(pos, heading, 36.0f, 2.0f, 1.8f, 0.6f, 2.0f, 0.25f, 0);
            if (f3CC == 4 && eRand() < 0x1770)
                item::dropItem(pos, "arrows");
        }
        death();
        break;
    }
    }
    state = newState;
}

// Item 1 (its weapon) or 2 (its shield) falls off the hand as a physical prop.
void Goblin::dropItem(int item)
{
    int which = 0;
    int flags = 1;
    int hand = 0;
    if (item == 1) {
        which = f3DC;
        f3DC = 0;
        flags = 0x101;
    } else if (item == 2) {
        which = f3E0;
        f3E0 = 0;
        hand = 1;
    }
    flags |= which == 3 ? 0x2000 : 0x4000;
    if (which) {
        Point3 held = pos;
        Point3 dir;
        modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading - 0x4001, &animation, hand, &held, &dir, 1.0f);
        PhProp *prop = (PhProp *)blockAlloc(sizeof(PhProp));
        if (prop)
            new (prop) PhProp(held, (char *)goblinWeaponResourceMap[0].id, (char *)goblinWeaponResourceMap[which].id,
                              (char *)goblinWeaponResourceMap[which + 7].id, 1, flags, 0, 1.0f);
    }
}

void objectAddToRunList(GameObject *o);

// Hits the first creature it touches that its owner may attack, once, for its life as the damage.
void SnowballSpell::msg_collision(GameObject *other)
{
    if (f6C == 0) {
        if (owner.first && other && (other->flags & 0x20)) {
            GameObject *ow = (GameObject *)owner.first->object;
            if (ow->flags & 0x40) {
                if (other->flags & 0x40 || ((Creature *)other)->charmTimer)
                    return;
            } else if (!(other->flags & 0x40)) {
                return;
            }
            if (((Creature *)ow)->charmTimer) {
                if (other->flags & 0x40)
                    return;
                if (((Creature *)other)->charmTimer)
                    return;
            }
        } else if (other && !(other->flags & 0x20)) {
            f6C = 1;
        }
        if (other) {
            if (other->flags & 0x40) {
                if ((int)eRand() < 0)
                    return;
            } else if (other->flags & 0x20) {
                if (((Creature *)other)->flags64 & 0x200)
                    return;
            }
        }
        item::description desc;
        gameAttackResolver(other, this, (float)life, (float)life, 100000, 0, 0, 0, &desc, false);
        f6C = 1;
    }
}

SnowballSpell::SnowballSpell(Point3 at, Point3 d, int l, GameObject *owner)
    : Projectile(at, owner, 0)
{
    dir = d;
    expireFrame = frameNm + 300;
    life = l;
    f6C = 0;
    objectAddToRunList(this);
}

#include "player.h"

// Sets the parameters of its type (f3CC), then the attribute its variant (fD0) gives to its attacks.
void Goblin::initType(bool flag)
{
    glowType = 0;
    flags64 &= ~(0x26LL << 32);
    int state = f3CC;
    if (state == 0) {
        setParameters(0.7f, 0.7f, 0.7f, 0.7f, 0.8f, !flag);
        flags64 |= 0x8000LL << 18;
    } else if (state == 1) {
        setParameters(1.5f, 1.5f, 0.7f, 1.5f, 1.5f, !flag);
        flags64 |= 0x8000LL << 18;
    } else if (state == 3) {
        radius = 25.0f;
        speedScale = 1.4f;
        setParameters(1.6f, 1.4f, 1.5f, 1.4f, 1.5f, !flag);
        flags64 |= 0x8000LL << 22;
        resist[3] = 0.2f;
    } else if (state == 2) {
        setParameters(2.0f, 1.6f, 0.7f, 1.4f, 1.6f, !flag);
        flags64 |= 0x8000LL << 22;
        resist[3] = 0.2f;
    } else if (state == 4) {
        setParameters(0.8f, 0.8f, 0.7f, 0.8f, 0.8f, !flag);
        flags64 |= 0x8000LL << 18;
        int v = (int)(ptrint)fD0;
        if (v != 1) {
            if (v > 0) {
                if (v < 4)
                    glowType = 2;
            }
        } else {
            glowType = 3;
        }
    } else if (state == 5) {
        setParameters(0.8f, 1.0f, 0.7f, 1.0f, 1.6f, !flag);
        resist[4] = 0.2f;
        glowType = 6;
        flags64 |= 0x8000LL << 19;
    }
    item::description *d = &attack;
    clearAttributes(d);
    if (f3CC != 4) {
        switch ((ptrint)fD0) {
        case 1:
            {
                int base = skills[12]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
                float range = (float)base * 0.2f;
                setAttribute(d, 0x18, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
            }
            glowType = 1;
            break;
        case 2:
            {
                int base = skills[14]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
                float range = (float)base * 0.2f;
                setAttribute(d, 0x16, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
            }
            glowType = 3;
            break;
        case 3:
            {
                int base = skills[13]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
                float range = (float)base * 0.2f;
                setAttribute(d, 0x15, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
            }
            glowType = 2;
            break;
        case 4:
            {
                int base = skills[26]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
                float range = (float)base * 0.2f;
                setAttribute(d, 0x17, base, base + (int)(range * ((float)(int)eRand() * 0.0000152587890625f)), 0);
            }
            glowType = 4;
            break;
        }
    }
}

int soundPlaySequence(AnimationHeader *h, Point3 at, float volume);
extern ParticleDef iceballParticle1;
// Draft (167/284 aligned, size 0x444 vs 0x470; retail keeps more values live across the calls, e.g. &pos in a saved
// register): spins and throws ice particles, flies on along dir; when its time is up or it hits the floor it plays a sound,
// bursts into 7 boulder props and deletes itself.
void SnowballSpell::msg_run()
{
    Point3 v, p;
    for (int n = 0; n < 1; n++) {
        inSphere(this, &p);
        p *= 6.0f;
        p += pos;
        inSphere(this, &v);
        v *= 5.0f;
        P_AddParticle(&iceballParticle1, &p, &v, 0.0f);
    }
    roll -= 2000;
    int r = move(dir);
    if ((r & 2) && f6C)
        expireFrame = 0;
    if (r & 1)
        expireFrame = 0;
    if (frameNm >= expireFrame) {
        char name[64];
        sprintf(name, "expl_ice%d.anm", eRand() % 3 + 1);
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), pos, 1.0f);
        addEffect(10, pos);
        for (int i = 0; i < 7; i++) {
            PhProp *c = new (blockAlloc(sizeof(PhProp))) PhProp(pos, "fx.lmp", "boulder.vif", "boulder.tex", 1 << i, 0x112, 0, 1.0f);
            if (c) {
                c->speed.x = c->speed.x * 0.3f + dir.x * 0.3f;
                c->speed.y = c->speed.y * 0.3f + dir.y * 0.3f;
                c->speedZ *= 0.6f;
                c->initStuff(0x112);
            }
        }
        delete this;
    }
}

