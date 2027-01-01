// Soul::msg_run (main/Soul), on its own.
#include "gameobject.h"
#include "creature.h"
#include "soul.h"
#include "insphere.h"
#include "math3d.h"
#include "net.h"
#include "player.h"
#include "vec.h"

float worldFindHeight(_worldHeader *w, Point3 at, float maxDelta);
void matRot(Matrix34 *m, int axis, short ang);
void modelGetAttachmentMatrix(_modelHeader *m, AnimationState *anim, int which, Matrix34 *out, float scale);
extern _worldHeader *world;
extern ParticleDef soulParticle;

inline float distance(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

inline bool within(const Point3 &a, const Point3 &b, float reach) { return distance(a, b) <= reach; }

// A soul wanders and flees from the demon (state 14). Its minion carries it (owner), or throws it: then (17) it flies at the player it was given
// (prey) or ahead, and bursts on whom it hits or on the ground.
void Soul::msg_run()
{
    newDamageHandler(getModel());
    if (everyFrame(getModel()))
        return;
    if (!objectActivationCheck(600))
        return;
    int adv = creatureAdvanceAnimation(1.0f);
    slideBack(0.0f);
    updateEnemy();
    if (!owner.first && state != 17)
        move2(Point3(0.0f, 0.0f, 0.0f));
    switch (state) {
    case 13:
        if (f100 < stunStart)
            setState(1);
        break;
    case 0:
        if (!((frameNm ^ frameSlot) & 0xF) && demonNear())
            setState(14);
        else if (f100 < stunStart || bFarFromHome())
            setState(1);
        break;
    case 14:
        if (!((frameNm ^ frameSlot) & 0xF) && !demonNear())
            setState(0);
        break;
    case 1:
        if (!((frameNm ^ frameSlot) & 0xF) && demonNear()) {
            setState(14);
        } else {
            int there = steerAndRouteToPosition(wanderTarget);
            if (there || f100 < stunStart)
                setState(0);
        }
        break;
    case 3:
        if (!enemies.first)
            setState(0);
        break;
    case 5:
        if (bExitStatePersueIdle())
            setState(3);
        break;
    case 8:
    case 15:
        if (!(animation.status & 0x10))
            setState(14);
        break;
    case 10:
    case 24:
        if (!(flags & 2)) {
            int points = modelGetNmShadowPoints(getModel());
            for (int i = 0; points && i < 3; i++) {
                Point3 at;
                float spin;
                modelGetShadowPos(getModel(), &animation, pos, heading, (int)eRand() % points, &at, &spin, 0, speedScale);
                Point3 v = randomPoint(this);
                v.z = 0.0f;
                v *= 15.0f;
                if (!processing)
                    P_AddParticle(&soulParticle, &at, &v, 0.0f);
            }
            if (f100 < stunStart || (animation.status & 0x80)) {
                for (int i = 0; i < points; i++) {
                    Point3 at;
                    float spin;
                    modelGetShadowPos(getModel(), &animation, pos, heading, i, &at, &spin, 0, speedScale);
                    for (int j = 0; j < 2; j++) {
                        Point3 v = randomPoint(this);
                        v.z = 0.0f;
                        v *= 15.0f;
                        if (!processing)
                            P_AddParticle(&soulParticle, &at, &v, 0.0f);
                    }
                }
                flags |= 2;
                if (state == 10) {
                    objectAddToDeleteList(this);
                } else {
                    flags |= 9;
                    objectRemoveFromRunList(this);
                }
            }
        }
        break;
    case 17: {
        int points = modelGetNmShadowPoints(getModel());
        Matrix34 m;
        matMakeTransYawScale(&m, pos, heading + 0x5F40, speedScale);
        matRot(&m, 0, 0x4FA0);
        for (int i = 0; points && i < 3; i++) {
            Point3 at;
            float spin;
            modelGetShadowPos(getModel(), &animation, Point3(0.0f, 0.0f, 0.0f), -0x4000, (int)eRand() % points, &at, &spin, 0, speedScale);
            matTransform(&at, &m, &at);
            Point3 v = randomPoint(this);
            v.z = 0.0f;
            v *= 15.0f;
            P_AddParticle(&soulParticle, &at, &v, 0.0f);
        }
        bool hit = false;
        Point3 way;
        if (prey.first) {
            Creature *who = (Creature *)prey.first->object;
            Point3 target = who->pos;
            target.x += ((Creature *)prey.first->object)->vel2.x * 0.2f;
            target.y += ((Creature *)prey.first->object)->vel2.y * 0.2f;
            turnSpeed = 0.4f;
            turnToFace(0, target);
            way = ((Creature *)prey.first->object)->pos - pos;
            way *= 1.0f / sqrtf(dot(way, way));
            way.x = icos(heading);
            way.y = isin(heading);
            way *= 400.0f;
            if (way.z > -60.0f)
                way.z = -60.0f;
        } else {
            way.x = icos(heading) * 400.0f;
            way.y = isin(heading) * 400.0f;
            way.z = -80.0f;
        }
        for (int i = 0; i < 4; i++) {
            pos += way * 0.0041666665f;
            for (int p = 0; p < nmPlayers; p++) {
                if (player[p].creature && !(player[p].creature->flags & 8)) {
                    Point3 target = player[p].creature->pos;
                    target.z += player[p].creature->height * 0.5f;
                    Point3 at(pos.x + icos(heading) * 36.0f, pos.y + isin(heading) * 36.0f, pos.z);
                    if (within(at, target, radius + player[p].creature->radius)) {
                        gameAttackResolver(player[p].creature, this, 10.0f, 50.0f, 100000, 0, 0, 0x4000140, 0, false);
                        hit = true;
                        break;
                    }
                }
            }
        }
        if (hit || f100 < stunStart || pos.z < worldFindHeight(world, pos, 6.0f)) {
            objectAddToDeleteList(this);
            for (int i = 0; i < points; i++) {
                Point3 at;
                float spin;
                modelGetShadowPos(getModel(), &animation, Point3(0.0f, 0.0f, 0.0f), -0x4000, i, &at, &spin, 0, speedScale);
                matTransform(&at, &m, &at);
                for (int j = 0; j < 2; j++) {
                    Point3 v = randomPoint(this);
                    v.z = 0.0f;
                    v *= 15.0f;
                    P_AddParticle(&soulParticle, &at, &v, 0.0f);
                }
            }
        }
        break;
    }
    case 19:
        if (adv & 1) {
            int points = modelGetNmShadowPoints(getModel());
            for (int i = 0; i < points; i++) {
                Point3 at;
                float spin;
                modelGetShadowPos(getModel(), &animation, Point3(0.0f, 0.0f, 0.0f), -0x4000, i, &at, &spin, 0, speedScale);
                if (owner.first) {
                    Matrix34 held, bind;
                    ((Minion *)owner.first->object)->getSoulAttachMatrix(&held);
                    modelGetAttachmentMatrix((_modelHeader *)resources[3].anim, &animation, 0, &bind, 1.0f);
                    matInvert(&bind, &bind);
                    matMul(&held, &bind, &held);
                    matTransform(&at, &held, &at);
                }
                for (int j = 0; j < 2; j++) {
                    Point3 v = randomPoint(this);
                    v.z = 0.0f;
                    v *= 15.0f;
                    P_AddParticle(&soulParticle, &at, &v, 0.0f);
                }
            }
            flags |= 2;
            objectAddToDeleteList(this);
        }
        break;
    }
}
