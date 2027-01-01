// FemaleDarkElf::msg_run (main/FemaleDarkElf), on its own.
#include "monsters.h"
#include "vec.h"

void *blockAlloc(int size);
void floorAdd(Point3 pos, short heading, float size, int a, int b);
int strticmp(const char *a, const char *b);
extern float worldDifficulty;
extern Skill *skills[];
extern char levelName[];

#include "skillobjects.h"

inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

// f3C0 is the kind of elf: 0 fights hand to hand, 1 casts (state 13): a disease bolt, a poison rain, or she raises the dead.
void FemaleDarkElf::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    if (!objectActivationCheck(600))
        return;
    int adv = creatureAdvanceAnimation(1.0f);
    if (f3C0 == 1)
        slideBack(0.3f);
    else
        slideBack(0.5f);
    updateEnemy();
    switch (state) {
    case 0:
        if (enemyInZone(300.0f, 0x7FFF))
            setState(3);
        else if (enemyInZone(400.0f, 0x3E80))
            setState(3);
        else if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        if (enemyInZone(300.0f, 0x7FFF))
            setState(0);
        else if (enemyInZone(400.0f, 0x3E80))
            setState(0);
        else
            smartWander();
        break;
    case 7:
        if (f100 > stunStart && enemies.first)
            flee2((GameObject *)enemies.first->object);
        else
            setState(3);
        break;
    case 3:
        if (!enemies.first) {
            setState(0);
        } else if (f3C0 == 0) {
            if (enemyInZone(radius + 20.0f, 0x1770)) {
                setState(6);
            } else if (enemyInZone(radius + 20.0f, 0x7FFF)) {
                turnToFaceEnemy();
            } else if (objectIsCrowded((GameObject *)enemies.first->object, 400.0f, radius * 3.0f, 0)) {
                f100 = stunStart + eRand() % 240 + 240;
                setState(5);
            } else {
                steerAndRouteToEnemy();
            }
        } else {
            if (enemyInZone(100.0f, 0x7FFF))
                setState(7);
            else if (enemyInZone2(0.0f, 400.0f, heading, 0x7D0, 0.0f, 1))
                setState(13);
            else
                steerAndRouteToEnemy();
        }
        break;
    case 5:
        if (f3C0 == 0 && enemies.first && enemyInZone(radius + 20.0f, 0x1770)) {
            setState(6);
        } else if (f3C0 == 1 && enemyInZone2(0.0f, 400.0f, heading, 0x7D0, 0.0f, 1)) {
            setState(13);
        } else if (bExitStatePersueIdle()) {
            if (f100 < stunStart)
                setState(3);
            else if (enemies.first && !objectIsCrowded((GameObject *)enemies.first->object, 400.0f, radius * 3.0f, 1))
                setState(3);
        }
        break;
    case 14:
        if (f100 < stunStart)
            setState(3);
        break;
    case 6:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemies.first) {
            if (adv & 1)
                produceMeleeDamage(36.0f, statA, statB, statC, 8, &attack);
            if (animation.status & 8)
                turnToFaceEnemy();
            else
                flags64 |= 0x200;
        }
        if (!(animation.status & 8))
            f100 = f100 - 1;
        if (f100 <= 0)
            setState(3);
        break;
    case 13: {
        Point3 spread;
        spread.x = randf(this) * 5.0f;
        spread.y = randf(this) * 5.0f;
        spread.z = randf(this) * 50.0f + 50.0f;
        if (enemies.first) {
            Point3 target = pos + Point3(icos(heading), isin(heading), 0.0f) * 300.0f;
            findEnemyLeadPosition(400.0f, &target);
            turnToFaceEnemy();
            if (adv & 1) {
                int spell = eRand() & 1;
                Creature *dead = 0;
                if (strticmp(levelName + 0x51, "islcaves")) {
                    dead = (Creature *)ISeeDeadPeople(300.0f);
                    if (dead)
                        spell = 3;
                }
                switch (spell) {
                case 0: {
                    glow.r = 255;
                    glow.g = 255;
                    glow.b = 0;
                    glow.a = 50;
                    glow.r2 = 255;
                    glow.g2 = 255;
                    glow.b2 = 0;
                    glow.pad = 100;
                    short yaw = creatureFindLeadYaw((GameObject *)enemies.first->object, 350.0f);
                    new (blockAlloc(sizeof(DiseaseBolt)))
                        DiseaseBolt(yaw, (int)worldDifficulty, pos + Point3(0.0f, 0.0f, height * 0.5f), this, skills[4]);
                    break;
                }
                case 1:
                    glow.r = 0;
                    glow.g = 255;
                    glow.b = 0;
                    glow.a = 50;
                    glow.r2 = 0;
                    glow.g2 = 255;
                    glow.b2 = 0;
                    glow.pad = 100;
                    new (blockAlloc(sizeof(PoisonRain)))
                        PoisonRain((int)worldDifficulty, this, target, skills[24], (AnimationHeader *)resources[39].anim);
                    break;
                case 3:
                    if (dead) {
                        glow.r = 0;
                        glow.g = 128;
                        glow.b = 255;
                        glow.a = 50;
                        glow.r2 = 0;
                        glow.g2 = 128;
                        glow.b2 = 255;
                        glow.pad = 150;
                        dead->setState(15);
                        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_he_heal.anm"), dead, 1.0f);
                    }
                    break;
                }
            }
            if (!(animation.status & 8) && enemyInZone(100.0f, 0x7FFF))
                setState(7);
        }
        if (!(animation.status & 8))
            f100 = f100 - 1;
        if (f100 <= 0)
            setState(3);
        break;
    }
    case 8:
        if ((!(animation.status & 0x10) && !(animation.status & 0x20)) || 
            (!(animation.status & 0x10) && (animation.status & 0x20) && (animation.status & 0x80)))
            setState(3);
        break;
    case 9:
        if (stunEnd < stunStart)
            setState(3);
        break;
    case 10:
        if (animation.status & 0x80)
            objectRemoveFromRunList(this);
        if ((adv & 0x10) && !(flags & 2)) {
            Point3 at = pos;
            floorAdd(at, eRand(), (int)(eRand() % 10 + 20), 0, 1);
        }
        break;
    }
}
