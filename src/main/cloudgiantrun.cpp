// CloudGiant::msg_run (main/CloudGiant), on its own.
#include "../ptrint.h"
#include "skillbase.h"
#include "gameobject.h"
#include "creature.h"
#include "cloudgiant.h"
#include "attribute.h"
#include "fx.h"
#include "insphere.h"
#include "math3d.h"
#include "vec.h"

void *blockAlloc(int size);
void modelGetCharAttachmentPos(_modelHeader *m, Point3 pos, short heading, AnimationState *a, int which, Point3 *at, Point3 *dir, float speed);
void floorAdd(Point3 pos, short heading, float size, int a, int b);
void soundFadeStream(int stream);
void soundStopSound(int id);
void gameSetCameraShake(float amount, bool quiet);
float worldFindHeight(_worldHeader *w, Point3 at, float maxDelta);
float worldHitscanWithObjects(_worldHeader *w, Point3 from, Point3 to, float radius, GameObject *who, GameObject **hit, int a, int b);
int P_StartLightning(Point3 from, Point3 to, int width, int depth, float amp, float jitter, unsigned int color);
void P_MoveLightning(int id, Point3 from, Point3 to, int alpha, int width);
void matMakeTransYaw(Matrix34 *m, Point3 pos, short yaw);
void modelGetAttachmentMatrix(_modelHeader *m, AnimationState *anim, int which, Matrix34 *out, float scale);
void modelGetShadowPos(_modelHeader *m, Matrix34 *mat, int index, Point3 *out, float *outF);
extern _worldHeader *world;
extern ParticleDef breathParticle1;
extern char cutMode;
extern float worldDifficulty;
extern Skill *skills[];

inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

inline float distance(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

// Gives what an attack does besides: the power of a skill at this difficulty and up to a fifth more, in the slot that holds `type` or a free one; false when there
// is none.
inline bool addHarm(item::description *d, int type, Skill *skill, GameObject *who)
{
    int least = skill->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
    int most = least + (int)(least * 0.2f * randf(who));
    int seconds = 0;
    for (int i = 0; i < 4; i++) {
        if (d->attributes[i].type == -1 || d->attributes[i].type == type) {
            item::attribute *a = &d->attributes[i];
            d->attributes[i].type = type;
            d->attributes[i].value = least;
            d->attributes[i].v1 = most;
            a->v2 = seconds;
            return true;
        }
    }
    return false;
}

// The giant breathes frost (state 13), stamps the ground (14), throws his spear or, when he is angry, lightning along his sword (15), calls bolts that
// go round (17) and strikes (6, 16). While he is angry there is lightning on the sword; thrown, it flies on from f4F4 and f500 by f50C a frame.
void CloudGiant::msg_run()
{
    if (showCloud && !cutMode)
        fxRunWeapon(&d420, (_modelHeader *)resources[24].anim, &cloudState, pos, heading, (_modelHeader *)resources[1].anim, &animation, 0.5f, state == 6, 1,
                    speedScale, 0);
    if (angry && !cutMode)
        fxRunWeapon(&attack, (_modelHeader *)resources[22].anim, &swordState, pos, heading, (_modelHeader *)resources[1].anim, &animation, 1.0f,
                    state == 17 || state == 15, 0, speedScale, 0);
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    if (phase && !objectActivationCheck(1200))
        return;
    if (!objectActivationCheck(600))
        return;
    int adv = creatureAdvanceAnimation(1.0f);
    slideBack(0.0f);
    updateEnemy();
    switch (state) {
    case 0:
        if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        else if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        else if (f100 < stunStart)
            setState(0);
        else
            smartWander();
        break;
    case 3:
        if (!enemies.first) {
            setState(0);
        } else if (phase && !angry && !f518) {
            setState(18);
        } else if (enemyInZone(radius + 30.0f, 3000)) {
            if ((eRand() & 3) == 0)
                setState(16);
            else
                setState(6);
        } else if (f3C0 < stunStart) {
            unsigned short which = eRand() % 3;
            if (which == 0 && enemyInZone(250.0f, 3000)) {
                setState(13);
                f3C0 = stunStart + 360;
            } else if (which == 1 && !enemyInZone(200.0f, 3000) && enemyInZone2(0.0f, 500.0f, heading, 3000, 0.0f, 1)) {
                setState(15);
                f3C0 = stunStart + 360;
            } else if (which == 2) {
                if (angry)
                    setState(17);
                else
                    setState(14);
                f3C0 = stunStart + 360;
            }
        } else if (enemyInZone(radius + 30.0f, 0x7FFF)) {
            turnToFaceEnemy();
        } else {
            steerAndRouteToEnemy();
        }
        break;
    case 5:
        if (enemyInZone(radius + 30.0f, 3000)) {
            if (eRand() % 5 == 0)
                setState(16);
            else
                setState(6);
        } else if (f3C0 < stunStart) {
            unsigned short which = eRand() % 3;
            if (which == 0 && enemyInZone(250.0f, 3000)) {
                setState(13);
                f3C0 = stunStart + 480;
            } else if (which == 1 && !enemyInZone(200.0f, 3000) && enemyInZone(500.0f, 3000)) {
                setState(15);
                f3C0 = stunStart + 480;
            } else if (which == 2) {
                if (angry)
                    setState(17);
                else
                    setState(14);
                f3C0 = stunStart + 480;
            }
        } else if (bExitStatePersueIdle()) {
            setState(3);
        }
        break;
    case 6:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemies.first) {
            if (adv & 1) {
                item::description d;
                if ((ptrint)fD0 == 1)
                    addHarm(&d, 24, skills[12], this);
                produceMeleeDamage(36.0f, statA, statB, statC, 8, &d);
            }
            if (animation.status & 8)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 17:
        if (adv & 1) {
            float ground = worldFindHeight(world, pos, 6.0f);
            Point3 at(pos.x + icos(heading - 5000) * 50.0f, pos.y + isin(heading - 5000) * 50.0f, ground);
            new (blockAlloc(sizeof(BoltGoRound))) BoltGoRound(at, heading, 240, (AnimationHeader *)resources[30].anim);
            f3CC = stunStart + 240;
            angry = 0;
            f518 = 0;
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 18:
        if (adv & 1) {
            attack.pad10[0] = 0x96;
            attack.pad10[1] = 0x96;
            attack.pad10[2] = 0xC8;
            attack.pad10[3] = 0x1E;
            angry = 1;
            soundPlaySequence((AnimationHeader *)resources[28].anim, this, 1.0f);
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 13: {
        bool any = false;
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (adv & 1) {
            sound = soundPlaySequence((AnimationHeader *)resources[32].anim, this, 1.0f);
            f3C4 = 1;
        }
        if (f3C4) {
            Point3 from, way;
            modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, &animation, 2, &from, &way, speedScale);
            way *= 100.0f;
            for (int i = 0; i < 16; i++) {
                Point3 at, v;
                inSphere(this, &at);
                at *= 4.0f;
                at += from;
                inSphere(this, &v);
                v *= 30.0f;
                v += way;
                P_AddParticle(&breathParticle1, &at, &v, 0.0f);
            }
            if (!(stunStart & 0x1F)) {
                GameObject *found[128];
                Point3 lo(pos.x - 250.0f, pos.y - 250.0f, pos.z - height);
                Point3 hi(pos.x + 250.0f, pos.y + 250.0f, pos.z + height);
                objectFindInBox(lo, hi, found, 128);
                for (int i = 0; found[i]; i++) {
                    if (isEnemy(found[i]) && pointInZone(found[i]->pos, 0.0f, 250.0f, heading, 3000)) {
                        any = true;
                        item::description d;
                        int cold = skills[14]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
                        setAttribute(&d, 22, cold / 5, cold / 5, 0);
                        gameAttackResolver(found[i], this, statA / 10, statB / 10, 100000, 0, 0, 0x40440, &d, false);
                    }
                }
                if (!any)
                    f3C8 = 0;
            }
        }
        if (f3C8 < stunStart) {
            soundStopSound(sound);
            sound = -1;
            setState(3);
        }
        break;
    }
    case 14:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (adv & 1) {
            gameSetCameraShake(6.0f, false);
            GameObject *found[128];
            float reach = 256.0f;
            Point3 lo(pos.x - reach, pos.y - reach, pos.z - reach);
            Point3 hi(pos.x + reach, pos.y + reach, pos.z + reach);
            objectFindInBox(lo, hi, found, 128);
            for (int i = 0; found[i]; i++) {
                if (!(found[i]->flags & 0x20))
                    continue;
                if (found[i]->flags & 8)
                    continue;
                if (typeid(*found[i]) == typeid(CloudGiant))
                    continue;
                gameAttackResolver(found[i], this, statA / 2, statB / 2, 100000, 0xFF, 0, 0x4000000, 0, false);
                ((Creature *)found[i])->stun(60);
            }
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 16:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemies.first) {
            if (adv & 1)
                produceMeleeDamage(36.0f, statA, statB, statC, 0x100041, 0);
            if (animation.status & 8)
                turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 15:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemies.first) {
            if (adv & 1) {
                if (angry) {
                    Point3 target = pos + Point3(icos(heading), isin(heading), 0.0f) * 300.0f;
                    findEnemyLeadPosition(300.0f, &target);
                    Point3 from;
                    modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, &animation, 0, &from, 0, speedScale);
                    f50C = Point3(target.x - from.x, target.y - from.y, target.z + 36.0f - from.z);
                    f50C *= 1.0f / sqrtf(dot(f50C, f50C));
                    f50C *= 12.0f;
                    f4F4 = from;
                    f500 = from;
                    f518 = P_StartLightning(f4F4, f500, 200, 10, 8.0f, 16.5f, 0x5E808080);
                    f4F0 = 1;
                    angry = 0;
                    soundPlaySequence((AnimationHeader *)resources[31].anim, this, 1.0f);
                } else {
                    Point3 target = pos + Point3(icos(heading), isin(heading), 0.0f) * 300.0f;
                    findEnemyLeadPosition(400.0f, &target);
                    Point3 from;
                    modelGetCharAttachmentPos((_modelHeader *)resources[1].anim, pos, heading, &animation, 0, &from, 0, speedScale);
                    short yaw = 0x4000 - iatan2(target.x - from.x, target.y - from.y);
                    short turn = yaw - heading;
                    if (turn > 4000)
                        yaw = heading + 4000;
                    else if (turn < -4000)
                        yaw = heading - 4000;
                    Point3 vel(target.x - from.x, target.y - from.y, target.z + 36.0f - from.z);
                    vel *= 1.0f / sqrtf(dot(vel, vel));
                    vel *= 400.0f;
                    new (blockAlloc(sizeof(MissileWeapon)))
                        MissileWeapon(0, (_modelHeader *)resources[26].anim, (_texture *)resources[27].anim, from, vel, yaw - 0x4000, this, 0, 0, statA,
                                      statB / 2, 0, 0, statC, 4, 0);
                }
            }
            turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 8:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (!(animation.status & 0x10))
            setState(0);
        break;
    case 9:
        if (stunEnd < stunStart)
            setState(3);
        break;
    case 10:
        if (animation.status & 0x80) {
            soundFadeStream(0);
            objectRemoveFromRunList(this);
        }
        if ((adv & 1) && !(flags & 2)) {
            Point3 at = pos;
            at.x = pos.x + icos(heading) * 50.0f;
            at.y = pos.y + isin(heading) * 50.0f;
            at.z = pos.z;
            floorAdd(at, eRand(), (int)(eRand() % 20 + 50), 0, 1);
        }
        if ((adv & 2) && !(flags & 2))
            flags |= 1;
        break;
    }
    if (angry) {
        Matrix34 sword, body;
        modelGetAttachmentMatrix((_modelHeader *)resources[1].anim, &animation, 0, &sword, speedScale);
        matMakeTransYaw(&body, pos, heading + 0x4000);
        matMul(&sword, &sword, &body);
        float spin;
        modelGetShadowPos((_modelHeader *)resources[22].anim, &sword, 0, &f4F4, &spin);
        modelGetShadowPos((_modelHeader *)resources[22].anim, &sword, 0x50, &f500, &spin);
        if (!f518)
            f518 = P_StartLightning(f4F4, f500, 200, 10, 4.0f, 4.5f, 0x5E808080);
        P_MoveLightning(f518, f4F4, f500, 0x5E, -1);
    } else if (f4F0) {
        Point3 way = f500 - f4F4;
        GameObject *hit = 0;
        worldHitscanWithObjects(world, f4F4, way, 96.0f, this, &hit, 0, 0);
        if (hit && (hit->flags & 0x48) == 0x40) {
            item::description d;
            setAttribute(&d, 24, statA, statB, 0);
            gameAttackResolver(hit, 0, 0.0f, 0.0f, statC, 0, 0, 0x40, &d, false);
            soundPlaySequence((AnimationHeader *)resources[29].anim, this, 1.0f);
        }
        f4F4 += f50C;
        if (distance(f4F4, f500) > 96.0f)
            f500 += f50C;
        P_MoveLightning(f518, f4F4, f500, 0x5E, -1);
        if (distance(f4F4, pos) > 1000.0f) {
            f4F0 = 0;
            f518 = 0;
        }
        if (f500.z < worldFindHeight(world, f500, 6.0f)) {
            soundPlaySequence((AnimationHeader *)resources[29].anim, this, 1.0f);
            f518 = 0;
            f4F0 = 0;
        }
    }
}
