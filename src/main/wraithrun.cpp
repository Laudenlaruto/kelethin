// Wraith::msg_run (main/Wraith), on its own.
#include "skillbase.h"
#include "monsters.h"
#include "particle.h"
#include "attribute.h"
#include "insphere.h"
#include "vec.h"

void *blockAlloc(int size);
float worldFindHeight(_worldHeader *w, Point3 at, float maxDelta);
extern _worldHeader *world;
extern float worldDifficulty;
extern Skill *skills[];

inline double fabs(double x) { return __builtin_fabs(x); }
inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

// The wraith fades away while it has nobody to fight (fade: 100 = gone) and comes back to strike. It floats after its enemy, up and down too;
// where a step ahead is no deep fall it first raises a skeleton (state 15). State 13 is the blow that drinks life.
void Wraith::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    if (!objectActivationCheck(600))
        return;
    int adv = creatureAdvanceAnimation(1.0f);
    if (state != 10)
        updateEnemy();
    slideBack(0.0f);
    if (fade > 20)
        flags64 |= 0x54;
    else
        flags64 &= ~0x54;
    if (fade >= 99) {
        flags |= 1;
        if (enemies.first)
            heading = iatan2(((GameObject *)enemies.first->object)->pos.y - pos.y, ((GameObject *)enemies.first->object)->pos.x - pos.x);
    } else if (state != 10) {
        flags &= ~1;
    }
    switch (state) {
    case 0:
        if (fade < 100)
            fade++;
        if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        else if (enemyInZone(500.0f, 0x3E80))
            setState(3);
        else if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        if (fade < 100)
            fade++;
        if (enemyInZone(400.0f, 0x7FFF))
            setState(0);
        else if (enemyInZone(500.0f, 0x3E80))
            setState(0);
        else
            smartWander();
        break;
    case 3:
        if (fade > 60)
            fade--;
        if (fade < 60)
            fade++;
        if (!enemies.first) {
            setState(0);
        } else if (enemyInZone(radius + 20.0f, 6000)) {
            if (f3C4 < stunStart)
                setState(13);
            else
                setState(6);
        } else if (enemyInZone(radius + 20.0f, 0x7FFF)) {
            turnToFaceEnemy();
        } else {
            if (!list3C8.first) {
                if (fabs(worldFindHeight(world, pos + Point3(icos(heading), isin(heading), 0.0f) * 30.0f, 15.0f) - pos.z) < 6.0) {
                    setState(15);
                    break;
                }
            }
            turnToFaceEnemy();
            float speed = moveSpeed;
            Point3 step(icos(heading) * speed, isin(heading) * speed, speed * 0.25);
            pos.x += step.x * 0.016666667f;
            pos.y += step.y * 0.016666667f;
            if (((GameObject *)enemies.first->object)->pos.z < pos.z)
                pos.z -= 0.16666667f;
            else if (pos.z < ((GameObject *)enemies.first->object)->pos.z)
                pos.z += 0.16666667f;
            objectUpdateInGrid(this);
        }
        break;
    case 5:
        if (enemyInZone(radius + 20.0f, 6000)) {
            if (f3C4 < stunStart)
                setState(13);
            else
                setState(6);
        } else if (bExitStatePersueIdle()) {
            setState(3);
        }
        break;
    case 6:
        if (enemies.first) {
            if (adv & 1)
                produceMeleeDamage(36.0f, statA, statB, statC, 8, 0);
            turnToFaceEnemy();
            if (((GameObject *)enemies.first->object)->pos.z < pos.z)
                pos.z -= 0.16666667f;
            else if (pos.z < ((GameObject *)enemies.first->object)->pos.z)
                pos.z += 0.16666667f;
            objectUpdateInGrid(this);
        }
        if (fade > 0)
            fade -= 2;
        if (!(animation.status & 8))
            setState(3);
        break;
    case 13:
        if (enemies.first) {
            if (adv & 1) {
                item::description d;
                int drain = skills[14]->evaluateCreatureRampAtRank(0, (int)worldDifficulty);
                setAttribute(&d, 22, drain, drain, 0);
                if (produceMeleeDamage(36.0f, statA, statB, statC, 0x404, &d))
                    hitPoints += maxHitPoints * 0.06666667f;
                if (hitPoints > maxHitPoints)
                    hitPoints = maxHitPoints;
            }
            turnToFaceEnemy();
            if (((GameObject *)enemies.first->object)->pos.z < pos.z)
                pos.z -= 0.16666667f;
            else if (pos.z < ((GameObject *)enemies.first->object)->pos.z)
                pos.z += 0.16666667f;
            objectUpdateInGrid(this);
        }
        if (fade > 0)
            fade -= 2;
        if (!(animation.status & 8))
            setState(3);
        break;
    case 15:
        if (adv & 1) {
            Point3 at = pos + Point3(icos(heading), isin(heading), 0.0f) * 30.0f;
            at.z = worldFindHeight(world, at, 15.0f) + 1.0f;
            static char *skelname = "Skeleton";
            Skeleton *s = new (blockAlloc(sizeof(Skeleton))) Skeleton(at, heading, 0, skelname, 0);
            if (s) {
                s->glow.r = 0;
                s->glow.g = 0x80;
                s->glow.b = 0xFF;
                s->glow.a = 0x32;
                s->glow.r2 = 0;
                s->glow.g2 = 0x80;
                s->glow.b2 = 0xFF;
                s->glow.pad = 0x96;
                s->flags64 |= 0x1000000;
                listOnewayLink(&list3C8, LINKS(s), s);
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_he_heal.anm"), s, 1.0f);
            }
        }
        if (fade > 0)
            fade -= 2;
        if (!(animation.status & 8))
            setState(3);
        break;
    case 14:
        if (fade > 70)
            fade -= 2;
        if (fade < 70)
            fade += 2;
        if (f100 < stunStart)
            setState(3);
        break;
    case 9:
        if (stunEnd < stunStart)
            setState(0);
        break;
    case 8:
        if (!(animation.status & 0x10))
            setState(3);
        break;
    case 10: {
        static ParticleDef wraithParticle(10, 10, 30, 10, 10, 10, 30, 0, 10.62f, 50.75f, -10.0f, 2, 0, 2, 0);
        if (fade < 100) {
            fade++;
            float volume = 0.0f;
            int points = modelGetNmShadowPoints((_modelHeader *)resources[1].anim);
            for (int i = 0; i < 3; i++) {
                Point3 at;
                float size;
                modelGetShadowPos((_modelHeader *)resources[1].anim, &animation, pos, heading, (int)eRand() % points, &at, &size, 0, 1.0f);
                volume += size * size * size;
                while (volume > 0.0f) {
                    volume -= 80900000000.0f;
                    float spread = size * 0.00001f * 35.35f;
                    Point3 from((randf(this) - 0.5f) * spread, (randf(this) - 0.5f) * spread, (randf(this) - 0.5f) * spread);
                    from += at;
                    Point3 vel = randomPoint(this);
                    vel *= 5.0f;
                    P_AddParticle(&wraithParticle, &from, &vel, 0.0f);
                }
            }
        } else {
            objectAddToDeleteList(this);
        }
        break;
    }
    }
}
