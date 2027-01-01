// Unit main/WoodElfSoldier.
#include "monsters.h"
#include "list.h"
#include "vec.h"
#include "player.h"

void matMakeTransYaw(Matrix34 *m, Point3 pos, short yaw);
void matRot(Matrix34 *m, int axis, short ang);

extern GameObject::resourceMap wesResourceMap[];
int strticmp(const char *a, const char *b);
void objectAddToRunList(GameObject *o);
void objectAddToSlowRunList(GameObject *o);

// Soldier, archer, spearman or scout (0 to 3: a random one that is mostly 0 unless the name says otherwise); the scout is
// run every frame, the others from the slow list.
WoodElfSoldier::WoodElfSoldier(Point3 pos, short h, char **tags, char *name)
    : Creature(pos, h, wesResourceMap, (float)(int)(eRand() % 14 + 4), tags)
{
    c28 = 0x28;
    moveSpeed = 100.0f;
    turnSpeed = 1.2f;
    radius = 20.0f;
    createdFrame = frameNm;
    flags64 |= 0x800040000LL;
    flags |= 0x1000000;
    active = 0;
    state = 0;
    arrowActive = 0;
    setParameters(2.0f, 2.0f, 0.3f, 0.3f, 1.0f, 1);
    charmTimer = -1;
    f3C8 = 0;
    variant = (unsigned short)(eRand() % 3);
    if (variant != 0) {
        if (eRand() % 3 != 0)
            variant = 0;
    }
    if (!strticmp(name, "woodelfsoldier"))
        variant = 0;
    else if (!strticmp(name, "woodelfarcher"))
        variant = 1;
    else if (!strticmp(name, "woodelfspear"))
        variant = 2;
    else if (!strticmp(name, "woodelfscout"))
        variant = 3;
    initType();
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    animInitState(&animation);
    setState(0);
    f100 = 0;
    if (variant == 3) {
        active = 1;
        objectAddToRunList(this);
    } else {
        objectAddToSlowRunList(this);
    }
    setAnimEventFlags(0x11, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x18, 0.48f, 1, 1.1f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x19, 3.15f, 1, 3.9f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x22, 0.3f, 1, 1.5f, 2, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x1B, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x23, 0.3f, 1, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    setAnimEventFlags(0x26, 0.5f, 0x10, 0.0f, 0, 0.0f, 0, 0.0f, 0);
    finishConstruction();
}

// Picks the model chunks of its variant (0: 0x80, 1: 0x100 and it becomes a commander, 3: 0x4000, else 0x200).
void WoodElfSoldier::initType()
{
    if (variant == 0) {
        chunkSet = 0x80;
    } else if (variant == 1) {
        addCommander();
        chunkSet = 0x100;
    } else if (variant == 3) {
        chunkSet = 0x4000;
    } else {
        chunkSet = 0x200;
    }
}

// Links itself and the commander found for it to each other (the list at 0x3C0 of each); 1 when there is one, else 0.
int WoodElfSoldier::joinCommander()
{
    WoodElfSoldier *c = findCommander();
    if (c) {
        listOnewayLink(&f3C0, LINKS(c), c);
        listOnewayLink(&c->f3C0, LINKS(this), this);
        return 1;
    }
    return 0;
}

// Cuts the mutual link to its commander: both lists (the commander's at 0x3C0 too) are destroyed and cleared.
void WoodElfSoldier::leaveCommander()
{
    if (f3C0.first) {
        ListHead *mine = &f3C0;
        ListHead *other = &((WoodElfSoldier *)mine->first->object)->f3C0;
        listDestroy(other);
        other->first = 0;
        listDestroy(mine);
        mine->first = 0;
    }
}

// Flies the arrow along its yaw (400 units a second, with a downward slope) and ends it when it drops below z = 0.
void WoodElfSoldier::moveArrow()
{
    if (arrowActive) {
        Point3 v(icos(arrowYaw) * 400.0f, isin(arrowYaw) * 400.0f, isin(-0x2000) * 400.0f);
        Point3 d = v * 0.0166666657f;
        arrowPos += d;
        if (arrowPos.z < 0.0f)
            arrowActive = 0;
    }
}

// Draws the flying arrow (the first global item's model) at its position, turned along its yaw and pitched down.
void WoodElfSoldier::drawArrow()
{
    if (arrowActive) {
        Matrix34 mat;
        matMakeTransYaw(&mat, arrowPos, arrowYaw - 0x4000);
        matRot(&mat, 0, -0x1C18);
        modelDraw((_modelHeader *)item::globalItem[0].resource0, (_texture *)item::globalItem[0].resource1, 3, arrowPos, &mat,
                  0, -1, 0, 0);
    }
}

// The shot: without a dialogScript tag it hides the quiver chunk and looses an arrow from its chest along its heading.
void WoodElfSoldier::msg_trigger(int id)
{
    if (!findTagString("dialogScript", 0)) {
        chunkSet &= ~0x400;
        activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
        Point3 at(pos.x, pos.y, pos.z + 58.0f);
        Point3 dir(icos(heading) * 400.0f, isin(heading) * 400.0f, 0.0f);
        char name[0x40];
        sprintf(name, "swsh_arrow%d.anm", (eRand() & 3) + 1);
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
        new (blockAlloc(sizeof(MissileWeapon)))
            MissileWeapon(0, (_modelHeader *)item::globalItem[0].resource0, (_texture *)item::globalItem[0].resource1, at, dir,
                          heading - 0x4000, this, 0, 0, statA, statB / 2, 0, 0, statC, 4, 0);
    } else {
        Creature::msg_trigger(id);
    }
}

// Takes itself out of the commander list: destroys the entry whose commander is this soldier.
void WoodElfSoldier::deleteCommander()
{
    for (int i = 0; i < 10; i++) {
        ListHead *e = &m_commanderList[i];
        if (e->first && e->first->object == this)
            listDestroy(e);
    }
}

// The nearest commander (within 600 units) that is not flagged 8 and has no soldier yet; leaves its own commander first.
WoodElfSoldier *WoodElfSoldier::findCommander()
{
    float best = 360000.0f;
    WoodElfSoldier *found = 0;
    if (f3C0.first)
        leaveCommander();
    ListHead *l = m_commanderList;
    for (int i = 9; i >= 0; i--, l++) {
        if (!l->first)
            continue;
        WoodElfSoldier *o = (WoodElfSoldier *)l->first->object;
        if (o->flags & 8)
            continue;
        if (o->f3C0.first)
            continue;
        Point3 *a = &pos;
        Point3 *b = &o->pos;
        float dx = a->x - b->x;
        float dy = a->y - b->y;
        float dz = a->z - b->z;
        float d = dx * dx + dy * dy + dz * dz;
        if (d < best) {
            found = o;
            best = d;
        }
    }
    return found;
}

// Whether the floor 30 units ahead, behind or to either side is more than 100 below the soldier (never while the byte at
// 0x23A is set).
bool WoodElfSoldier::bNextToEdge()
{
    float len = 30.0f;
    if (processing)
        return false;
    Point3 at = pos;
    at += Point3(icos(0) * len, isin(0) * len, 0.0f);
    if (worldFindStandHeight(world, at, 10.0f) < pos.z - 100.0f)
        return true;
    at = pos + Point3(icos(0x4000) * len, isin(0x4000) * len, 0.0f);
    if (worldFindStandHeight(world, at, 10.0f) < pos.z - 100.0f)
        return true;
    at += Point3(icos(0x7FFF) * len, isin(0x7FFF) * len, 0.0f);
    if (worldFindStandHeight(world, at, 10.0f) < pos.z - 100.0f)
        return true;
    at += Point3(icos(-0x4000) * len, isin(-0x4000) * len, 0.0f);
    if (worldFindStandHeight(world, at, 10.0f) < pos.z - 100.0f)
        return true;
    return false;
}

// Picks the first of the four directions (0, 0x4000, 0x7FFF, -0x4000) whose point 30 units away has a drop of more than
// 100 below it, makes it the wander target and turns towards it.
void WoodElfSoldier::TurnToFaceEdge()
{
    Point3 at = pos;
    at += Point3(icos(0) * 30.0f, isin(0) * 30.0f, 0.0f);
    if (worldFindStandHeight(world, at, 10.0f) < pos.z - 100.0f) {
        wanderTarget = at;
    } else {
        at = pos + Point3(icos(0x4000) * 30.0f, isin(0x4000) * 30.0f, 0.0f);
        if (worldFindStandHeight(world, at, 10.0f) < pos.z - 100.0f) {
            wanderTarget = at;
        } else {
            at += Point3(icos(0x7FFF) * 30.0f, isin(0x7FFF) * 30.0f, 0.0f);
            if (worldFindStandHeight(world, at, 10.0f) < pos.z - 100.0f) {
                wanderTarget = at;
            } else {
                at += Point3(icos(-0x4000) * 30.0f, isin(-0x4000) * 30.0f, 0.0f);
                if (worldFindStandHeight(world, at, 10.0f) < pos.z - 100.0f)
                    wanderTarget = at;
            }
        }
    }
    turnToFace(0, wanderTarget);
}

// Item 1 knocked off: each variant sets its chunk flag and drops two props (draw flags per variant), then the active chunks
// are worked out again.
void WoodElfSoldier::dropItem(int item)
{
    if (item == 1) {
        int propFlags = 0x4001;
        if (variant == 0) {
            chunkSet |= 0x800;
            PhProp *p = (PhProp *)blockAlloc(sizeof(PhProp));
            if (p)
                new (p) PhProp(pos, heading, (_modelHeader *)resources[1].anim, &animation, (char *)resources[0].id,
                               (char *)resources[1].id, (char *)resources[2].id, 0x34000000, propFlags, 0, 1.0f);
            p = (PhProp *)blockAlloc(sizeof(PhProp));
            if (p)
                new (p) PhProp(pos, heading, (_modelHeader *)resources[1].anim, &animation, (char *)resources[0].id,
                               (char *)resources[1].id, (char *)resources[2].id, 0x40000000, propFlags, 0, 1.0f);
        }
        if (variant == 1) {
            chunkSet |= 0x1000;
            PhProp *p = (PhProp *)blockAlloc(sizeof(PhProp));
            if (p)
                new (p) PhProp(pos, heading, (_modelHeader *)resources[1].anim, &animation, (char *)resources[0].id,
                               (char *)resources[1].id, (char *)resources[2].id, 0x1800000, propFlags, 0, 1.0f);
            p = (PhProp *)blockAlloc(sizeof(PhProp));
            if (p)
                new (p) PhProp(pos, heading, (_modelHeader *)resources[1].anim, &animation, (char *)resources[0].id,
                               (char *)resources[1].id, (char *)resources[2].id, 0x2000000, propFlags, 0, 1.0f);
        }
        if (variant == 2) {
            chunkSet |= 0x2000;
            PhProp *p = (PhProp *)blockAlloc(sizeof(PhProp));
            if (p)
                new (p) PhProp(pos, heading, (_modelHeader *)resources[1].anim, &animation, (char *)resources[0].id,
                               (char *)resources[1].id, (char *)resources[2].id, 0x34000000, propFlags, 0, 1.0f);
            p = (PhProp *)blockAlloc(sizeof(PhProp));
            if (p)
                new (p) PhProp(pos, heading, (_modelHeader *)resources[1].anim, &animation, (char *)resources[0].id,
                               (char *)resources[1].id, (char *)resources[2].id, 0x180000, propFlags, 0, 1.0f);
        }
        if (variant == 3) {
            chunkSet |= 0x1000;
            PhProp *p = (PhProp *)blockAlloc(sizeof(PhProp));
            if (p)
                new (p) PhProp(pos, heading, (_modelHeader *)resources[1].anim, &animation, (char *)resources[0].id,
                               (char *)resources[1].id, (char *)resources[2].id, 0x1800000, propFlags, 0, 1.0f);
            p = (PhProp *)blockAlloc(sizeof(PhProp));
            if (p)
                new (p) PhProp(pos, heading, (_modelHeader *)resources[1].anim, &animation, (char *)resources[0].id,
                               (char *)resources[1].id, (char *)resources[2].id, 0x2000000, propFlags, 0, 1.0f);
        }
        activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    }
}

// The soldier's states: standing (0), wandering (1), walking (2), chasing (3), fleeing (7), the attacks (5, 6, 14, 15),
// the flinches (8, 13), idle (9) and death (10).
void WoodElfSoldier::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    if (newState == 13)
        flags64 |= 0x200;
    else
        flags64 &= ~0x200;
    switch (newState) {
    case 0:
        f100 = stunStart + eRand() % 120 + 120;
        if (variant == 1 && bNextToEdge())
            f100 = stunStart + eRand() % 60;
        if (variant == 0)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[18].anim, 0.3f, 3);
        else if (variant == 1)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[21].anim, 0.3f, 3);
        else if (variant == 2)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[30].anim, 0.3f, 3);
        else if (variant == 3)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[31].anim, 0.3f, 3);
        break;
    case 1:
        resetRouting();
        wanderTarget = Point3(getSmartRandomDestination(300));
        moveSpeed = 100.0f;
        if (variant == 0)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[20].anim, 0.3f, 3);
        if (variant == 1)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[26].anim, 0.3f, 3);
        if (variant == 2)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[20].anim, 0.3f, 3);
        if (variant == 3) {
            moveSpeed = 150.0f;
            animAddTransitionTo(&animation, (AnimationHeader *)resources[33].anim, 0.3f, 3);
        }
        animGlobalSync(&animation);
        f100 = stunStart + eRand() % 120 + 300;
        break;
    case 2:
        resetRouting();
        moveSpeed = 100.0f;
        if (variant == 0)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[20].anim, 0.3f, 3);
        if (variant == 1)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[26].anim, 0.3f, 3);
        if (variant == 2)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[20].anim, 0.3f, 3);
        if (variant == 3)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[37].anim, 0.3f, 3);
        animGlobalSync(&animation);
        break;
    case 7:
        resetRouting();
        moveSpeed = 150.0f;
        if (variant == 0)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[19].anim, 0.3f, 3);
        if (variant == 1)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[23].anim, 0.3f, 3);
        if (variant == 2)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[19].anim, 0.3f, 3);
        if (variant == 3)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[33].anim, 0.3f, 3);
        f100 = stunStart + 120;
        animGlobalSync(&animation);
        break;
    case 3:
        resetRouting();
        if (variant == 0) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[19].anim, 0.3f, 3);
            moveSpeed = 150.0f;
        }
        if (variant == 1) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[26].anim, 0.3f, 3);
            moveSpeed = 100.0f;
        }
        if (variant == 2) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[19].anim, 0.3f, 3);
            moveSpeed = 150.0f;
        }
        if (variant == 3) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[33].anim, 0.3f, 3);
            moveSpeed = 150.0f;
        }
        animGlobalSync(&animation);
        break;
    case 5:
        if (variant == 0)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[18].anim, 0.1f, 3);
        if (variant == 2)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[30].anim, 0.1f, 3);
        if (variant == 3)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[32].anim, 0.1f, 3);
        if (variant == 1)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[21].anim, 0.1f, 3);
        break;
    case 13:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[29].anim, 0.3f, 3);
        f100 = stunStart + 60;
        break;
    case 6:
        if (variant == 0) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[18].anim, 0.1f, 3);
            animAddOneShot(&animation, (AnimationHeader *)resources[17].anim, 0.1f, 0.1f, 8);
        }
        if (variant == 2) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[30].anim, 0.1f, 3);
            animAddOneShot(&animation, (AnimationHeader *)resources[27].anim, 0.1f, 0.1f, 8);
        }
        if (variant == 3) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[32].anim, 0.1f, 3);
            animAddOneShot(&animation, (AnimationHeader *)resources[35].anim, 0.1f, 0.1f, 8);
        }
        f100 = eRand() % 10;
        break;
    case 15:
        if (variant == 1) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[21].anim, 0.1f, 3);
            animAddOneShot(&animation, (AnimationHeader *)resources[24].anim, 0.1f, 0.1f, 8);
        }
        if (variant == 3) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[32].anim, 0.1f, 3);
            animAddOneShot(&animation, (AnimationHeader *)resources[24].anim, 0.1f, 0.1f, 8);
        }
        f100 = eRand() % 10 + 10;
        break;
    case 14:
        if (variant == 1) {
            animAddTransitionTo(&animation, (AnimationHeader *)resources[21].anim, 0.1f, 3);
            animAddOneShot(&animation, (AnimationHeader *)resources[25].anim, 0.1f, 0.1f, 8);
        }
        f100 = eRand() % 60 + 60;
        break;
    case 9:
        if (variant == 0)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[18].anim, 0.3f, 3);
        else if (variant == 1)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[21].anim, 0.3f, 3);
        else if (variant == 2)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[30].anim, 0.3f, 3);
        else if (variant == 3)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[31].anim, 0.3f, 3);
        break;
    case 8:
        if (state == 9)
            newState = 9;
        else if (state == 6 && (animation.status & 8))
            newState = 6;
        else if (variant == 2)
            animAddOneShot(&animation, (AnimationHeader *)resources[28].anim, 0.1f, 0.1f, 0x10);
        else
            newState = state;
        break;
    case 10:
        if (commanderValid())
            leaveCommander();
        if (!(flags & 2))
            dropItem(1);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[38].anim, 0.3f, 6);
        dropTreasure(pos, heading, 36.0f, 2.0f, 1.6f, 0.6f, 1.6f, 0.25f, 0);
        death();
        break;
    }
    state = newState;
}

// Puts itself in the first free entry of the commander list.
void WoodElfSoldier::addCommander()
{
    for (int i = 0; i < 10; i++) {
        if (!m_commanderList[i].first) {
            listOnewayLink(&m_commanderList[i], LINKS(this), this);
            break;
        }
    }
}
