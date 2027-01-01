// Unit main/Gnome.
#include "monsters.h"
#include "debugrecall.h"
#include "net.h"
#include "world.h"
#include "netlobby.h"

extern GameObject::resourceMap gnomeResourceMap[];
int strticmp(const char *a, const char *b);
void objectAddToSlowRunList(GameObject *o);

// Needs `Gnome(Point3 pos, short heading, char **tags, char *name);` in monsters.h's Gnome; declared there, an unmatched
// constructor shifts the build (netPlayerIsLocal), so the declaration waits for the match.
// A gnome of a random kind, or the kind the name says (soldier, worker or peasant).
Gnome::Gnome(Point3 pos, short heading, char **tags, char *name) : Creature(pos, heading, gnomeResourceMap, 10.0f, tags)
{
    turnSpeed = 1.2f;
    c28 = 15;
    radius = 15.0f;
    moveSpeed = 0.0f;
    damageTaken = 0.0f;
    createdFrame = frameNm;
    active = 0;
    species = 9;
    flags |= 0x1000000;
    flags64 |= 0x400040000LL;
    state = 0;
    f3CC = 0;
    charmTimer = -1;
    setParameters(1.4f, 1.2f, 1.0f, 1.0f, 1.0f, 1);
    f3C4 = eRand() % 3;
    if (!strticmp(name, "gnomesoldier"))
        f3C4 = 0;
    else if (!strticmp(name, "gnomeworker"))
        f3C4 = 1;
    else if (!strticmp(name, "gnomepeasant"))
        f3C4 = 2;
    initType();
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, chunkSet);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[3].anim, 1);
    objectAddToSlowRunList(this);
    finishConstruction();
}

void animAddOneShot(AnimationState *a, AnimationHeader *h, float f0, float f1, int mode);
void animGlobalSync(AnimationState *a);

void Gnome::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    switch (newState) {
    case 0:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[3].anim, 0.1f, 3);
        f100 = stunStart + eRand() % 0x78;
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        animAddTransitionTo(&animation, (AnimationHeader *)resources[19].anim, 0.1f, 0x803);
        f100 = stunStart + eRand() % 0x78 + 0x78;
        animGlobalSync(&animation);
        break;
    case 3:
        resetRouting();
        animAddTransitionTo(&animation, (AnimationHeader *)resources[19].anim, 0.1f, 0x803);
        animGlobalSync(&animation);
        break;
    case 5:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[12].anim, 0.1f, 3);
        break;
    case 6:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[12].anim, 0.1f, 3);
        animAddOneShot(&animation, (AnimationHeader *)resources[7 + eRand() % 3].anim, 0.1f, 0.1f, 8);
        f100 = eRand() % 0xF;
        break;
    case 8:
        if ((state == 6 && (animation.status & 8)) || state == 9)
            newState = state;
        else
            animAddOneShot(&animation, (AnimationHeader *)resources[11].anim, 0.1f, 0.1f, 0x10);
        break;
    case 9:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[3].anim, 0.1f, 3);
        break;
    case 13:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[15].anim, 0.1f, 3);
        break;
    case 10:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[3].anim, 0.1f, 6);
        death();
        break;
    }
    state = newState;
}

extern GameObject::resourceMap gnomenavigatorResourceMap[];
void objectAddToRunList(GameObject *o);

GnomeNavigator::GnomeNavigator(Point3 pos, short heading, char **tags) : Creature(pos, heading, gnomenavigatorResourceMap, 10.0f, tags)
{
    c28 = 15;
    radius = 15.0f;
    createdFrame = frameNm;
    species = 9;
    turnSpeed = 1.2f;
    flags |= 0x1000000;
    flags64 |= 0x400040000LL;
    charmTimer = -1;
    moveSpeed = 0.0f;
    damageTaken = 0.0f;
    active = 0;
    state = 0;
    setParameters(1.4f, 1.2f, 1.0f, 1.0f, 1.0f, 1);
    chunkSet = 0;
    activeChunks = modelGetActiveChunks((_modelHeader *)resources[1].anim, 0);
    animInitState(&animation);
    animAdd(&animation, (AnimationHeader *)resources[3].anim, 1);
    active = 1;
    objectAddToRunList(this);
    finishConstruction();
}

void GnomeNavigator::setState(int newState)
{
    if (setStateProcessing(&newState))
        return;
    switch (newState) {
    case 0:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[3].anim, 0.1f, 3);
        f100 = stunStart + eRand() % 0x78 + 0x3C;
        break;
    case 1:
        resetRouting();
        wanderTarget = getSmartRandomDestination(200);
        if (flags64 & 0xC00000)
            animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, 0.1f, 0x803);
        else
            animAddTransitionTo(&animation, (AnimationHeader *)resources[10].anim, 0.1f, 0x803);
        f100 = stunStart + eRand() % 0x78 + 0x12C;
        animGlobalSync(&animation);
        break;
    case 3:
        resetRouting();
        animAddTransitionTo(&animation, (AnimationHeader *)resources[6].anim, 0.1f, 0x803);
        animGlobalSync(&animation);
        break;
    case 5:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[3].anim, 0.1f, 6);
        break;
    case 10:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[3].anim, 0.1f, 6);
        death();
        break;
    case 9:
        animAddTransitionTo(&animation, (AnimationHeader *)resources[3].anim, 0.1f, 3);
        break;
    case 6:
    case 8:
        newState = state;
        break;
    }
    state = newState;
}

// Picks its chunk set: one of several bits by its type.
void Gnome::initType()
{
    if (f3C4 == 0)
        chunkSet = 1 << (eRand() % 9 + 14);
    else if (f3C4 == 1)
        chunkSet = 1 << ((eRand() & 1) + 12);
    else
        chunkSet = 1 << (eRand() % 12);
}

// When another gnome runs into it (outside cutscenes) while neither is stunned, it links that gnome and is stunned for
// 3 to 6 seconds.
void Gnome::msg_collision(GameObject *other)
{
    if (cutMode == 0 && f3CC < stunStart && other) {
        if (typeid(*other) == typeid(Gnome) && ((Gnome *)other)->f3CC < ((Gnome *)other)->stunStart) {
            listDestroy(&list3C8);
            listOnewayLink(&list3C8, &other->list00, other);
            setState(13);
            f3CC = stunStart + eRand() % 180 + 180;
        }
    }
    Creature::msg_collision(other);
}

// When it is not stunned and a gnome in state 13 touches it, it links that gnome and takes on its stun time plus 60.
void Gnome::msg_moveCollision(GameObject **others)
{
    if (f3CC < stunStart && *others && typeid(**others) == typeid(Gnome) && ((Creature *)*others)->state == 13) {
        listDestroy(&list3C8);
        listOnewayLink(&list3C8, &(*others)->list00, *others);
        setState(13);
        if (list3C8.first)
            f3CC = ((Gnome *)list3C8.first->object)->f3CC + 60;
    }
    Creature::msg_moveCollision(others);
}

// Each frame: state 0 starts wandering (1) when it has been idle long enough, 1 goes back to 0 once it reaches its target
// or the timer is over, 3 and 5 and 9 leave their state when done, and 10 (dying) leaves the run list.
void GnomeNavigator::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    if (!objectActivationCheck(600))
        return;
    creatureAdvanceAnimation(1.0f);
    slideBack(1.0f);
    updateEnemy();
    switch (state) {
    case 0:
        if (flags64 & 0xC00000) {
            if (f100 < stunStart)
                setState(1);
            else if (bFarFromHome())
                setState(1);
        }
        break;
    case 1: {
        int reached = steerAndRouteToPosition(wanderTarget);
        if (reached || f100 < stunStart)
            setState(0);
        break;
    }
    case 3:
        if (!enemies.first)
            setState(0);
        break;
    case 5:
        if (bExitStatePersueIdle())
            setState(3);
        break;
    case 9:
        if (stunEnd < stunStart)
            setState(3);
        break;
    case 10:
        if (animation.status & 0x80)
            objectRemoveFromRunList(this);
        break;
    }
}

// Each frame: type 0 gnomes in state 0 and 1 go hunting (3) when an enemy is in the zone, 3 closes in and attacks (6), 6
// swings and counts down, 13 (linked to another gnome) faces it until its stun is over.
void Gnome::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    if (!objectActivationCheck(600))
        return;
    int adv = creatureAdvanceAnimation(1.0f);
    slideBack(1.0f);
    updateEnemy();
    switch (state) {
    case 0:
        if (!f3C4 && enemyInZone(300.0f, 0x7FFF))
            setState(3);
        else if (!f3C4 && enemyInZone(400.0f, 0x3E80))
            setState(3);
        else if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        if (!f3C4 && enemyInZone(300.0f, 0x7FFF))
            setState(0);
        else if (!f3C4 && enemyInZone(400.0f, 0x3E80))
            setState(0);
        else
            smartWander();
        break;
    case 3:
        if (!enemies.first)
            setState(0);
        else if (enemyInZone(radius + 20.0f, 0x1770))
            setState(6);
        else if (enemyInZone(radius + 20.0f, 0x7FFF))
            turnToFaceEnemy();
        else
            steerAndRouteToEnemy();
        break;
    case 5:
        if (enemyInZone(radius + 20.0f, 0x1770))
            setState(6);
        else if (bExitStatePersueIdle())
            setState(3);
        break;
    case 6:
        if (enemies.first) {
            if (adv & 1)
                produceMeleeDamage(36.0f, statA, statB, statC, 8, 0);
            if (animation.status & 8)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            f100 = f100 - 1;
        if (f100 <= 0)
            setState(3);
        break;
    case 8:
        if (!(animation.status & 0x10))
            setState(3);
        break;
    case 9:
        if (stunEnd < stunStart)
            setState(3);
        break;
    case 13:
        if (list3C8.first) {
            turnToFace(0, ((GameObject *)list3C8.first->object)->pos);
            if (f3CC < stunStart) {
                f3CC = stunStart + 0x2D0;
                setState(0);
            }
        } else {
            setState(0);
        }
        break;
    case 10:
        if (animation.status & 0x80)
            objectRemoveFromRunList(this);
        break;
    }
}

// Whether the game camera is following the players.
static inline bool cameraFollows() { return gameCam->mode == 1; }

// Draws the gnome, then a bobbing exclamation mark over its head while its script says so.
void Gnome::msg_draw()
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

// Draws the gnome as Gnome::msg_draw does, which this copies.
void GnomeNavigator::msg_draw()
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
