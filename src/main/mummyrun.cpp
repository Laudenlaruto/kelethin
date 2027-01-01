// Mummy::msg_run (main/Mummy), on its own.
#include "../ptrint.h"
#include "spells.h"
#include "monsters.h"
#include "skillobjects.h"
#include "vec.h"

void *blockAlloc(int size);
void RandomTeleportSpell(GameObject *obj, Point3 *lookAt, float dist);
extern float worldDifficulty;
extern Skill *skills[];

inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

inline float distanceSquared(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

// In the plane.
inline float distance2(const Point3 &a, const Point3 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return sqrtf(dx * dx + dy * dy);
}

// The shamans (kinds 1, 3 and 5) keep away and cast (state 13), each its own three or four spells, or call back somebody dead that they see; when
// one is too near they vanish (15). Kind 4 also strikes with more reach (14) and may slam. f450 is set while the cone of fire burns, until f454.
void Mummy::msg_run()
{
    newDamageHandler((_modelHeader *)resources[1].anim);
    if (everyFrame((_modelHeader *)resources[1].anim))
        return;
    if (!objectActivationCheck(600))
        return;
    int adv = 0;
    if (!f450)
        adv = creatureAdvanceAnimation(1.0f);
    slideBack(0.5f);
    updateEnemy();
    switch (state) {
    case 0:
        if (enemyInZone(400.0f, 0x7FFF))
            setState(3);
        else if (enemyInZone(500.0f, 0x3E80))
            setState(3);
        else if ((type == 1 || type == 3 || type == 5) && enemyInZone2(0.0f, 500.0f, heading, 0x3E80, 0.0f, 1))
            setState(3);
        else if (f100 < stunStart)
            setState(1);
        break;
    case 1:
        if (enemyInZone(400.0f, 0x7FFF))
            setState(0);
        else if (enemyInZone(500.0f, 0x3E80))
            setState(0);
        else
            smartWander();
        break;
    case 3:
        if (!enemies.first) {
            setState(0);
        } else if (type == 1 || type == 3 || type == 5) {
            if (f458 < stunStart && enemyInZone(72.0f, 0x7FFF))
                setState(15);
            else if (enemyInZone2(0.0f, 400.0f, heading, 6000, 0.0f, 1))
                setState(13);
            else
                steerAndRouteToEnemy();
        } else {
            if (enemyInZone(radius + 40.0f, 6000)) {
                setState(6);
            } else if (type == 4 && enemyInZone(100.0f, 4000)) {
                setState(14);
            } else if (objectIsCrowded(((GameObject *)enemies.first->object), 500.0f, radius * 3.0f, 0)) {
                f100 = stunStart + eRand() % 240 + 240;
                setState(5);
            } else if (enemyInZone(radius + 40.0f, 0x7FFF)) {
                turnToFaceEnemy();
            } else if (eRand() % 30 == 0 && creature::numInRegion(((GameObject *)enemies.first->object)->pos, ((GameObject *)enemies.first->object)->radius * 1.75f) < 3) {
                int side = iatan2(((GameObject *)enemies.first->object)->pos.y - pos.y, ((GameObject *)enemies.first->object)->pos.x - pos.x) - ((GameObject *)enemies.first->object)->heading;
                if (side > -0x4000 && side < 0x4000)
                    setState(17);
                else
                    steerAndRouteToEnemy();
            } else {
                steerAndRouteToEnemy();
            }
        }
        break;
    case 17:
        if (enemies.first) {
            if (enemyInZone(radius + 40.0f, 6000))
                setState(6);
            else if (type == 4 && enemyInZone(100.0f, 4000))
                setState(14);
            else if (eRand() % 30 == 0 && distance2(((GameObject *)enemies.first->object)->pos, f45C) < 1.3333333f)
                setState(3);
            else
                steerAndRouteToEnemy();
            f45C = ((GameObject *)enemies.first->object)->pos;
        } else {
            setState(0);
        }
        break;
    case 5:
        if ((type == 1 || type == 3 || type == 5) && enemyInZone2(0.0f, 400.0f, heading, 6000, 0.0f, 1)) {
            setState(13);
        } else if ((type == 0 || type == 2 || type == 4) && enemyInZone(radius + 40.0f, 6000)) {
            setState(6);
        } else if (bExitStatePersueIdle()) {
            if (type == 1 || type == 3 || type == 5) {
                if (f100 < stunStart)
                    setState(3);
                else if (enemies.first)
                    turnToFaceEnemy();
            } else {
                if (f100 < stunStart)
                    setState(3);
                else if (enemies.first && !objectIsCrowded(((GameObject *)enemies.first->object), 500.0f, radius * 3.0f, 1))
                    setState(3);
            }
        }
        break;
    case 15:
        if (adv & 1)
            new (blockAlloc(sizeof(DustDevil))) DustDevil(pos);
        if (adv & 2) {
            flags |= 3;
            flags64 |= 0x20000000000LL;
            flags64 |= 0x800;
            soundPlaySequence((AnimationHeader *)resources[55].anim, this, 1.0f);
            if (distanceSquared(pos, home) > homeRadius * homeRadius) {
                pos = home;
                objectUpdateInGrid(this);
            } else if (enemies.first) {
                RandomTeleportSpell(this, &((GameObject *)enemies.first->object)->pos, 400.0f);
            } else {
                RandomTeleportSpell(this, 0, 400.0f);
            }
            new (blockAlloc(sizeof(DustDevil))) DustDevil(pos);
        }
        if (!(animation.status & 8)) {
            flags &= ~3;
            flags64 &= ~0x20000000800LL;
            setState(3);
        }
        break;
    case 6:
    case 14:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemies.first) {
            if (adv & 1) {
                int least = statA;
                int most = statB;
                if (type == 4 && (ptrint)fD0 == 3 && randf(this) < 0.5f) {
                    least *= 2;
                    most *= 2;
                    creatureSlamEffect((Creature *)enemies.first->object, 1);
                }
                produceMeleeDamage(36.0f, least, most, statC, 8, &attack);
            }
            turnToFaceEnemy();
        }
        if (!(animation.status & 8))
            setState(3);
        break;
    case 13:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (enemies.first) {
            if ((adv & 1) || f450) {
                attack.pad10[0] = 0xFF;
                attack.pad10[1] = 0x80;
                attack.pad10[2] = 0;
                attack.pad10[3] = 0x64;
                attack.pad18[0] = 0xFF;
                attack.pad18[1] = 0x80;
                attack.pad18[2] = 0;
                attack.pad18[3] = 0x64;
            }
            Point3 target = pos + Point3(icos(heading), isin(heading), 0.0f) * 300.0f;
            findEnemyLeadPosition(400.0f, &target);
            if (adv & 1) {
                Creature *dead = (Creature *)ISeeDeadPeople(300.0f);
                if (dead && randf(this) < 0.5f) {
                    glow.r = 0;
                    glow.g = 0x80;
                    glow.b = 0xFF;
                    glow.a = 0x32;
                    glow.r2 = 0;
                    glow.g2 = 0x80;
                    glow.b2 = 0xFF;
                    glow.pad = 0x96;
                    dead->setState(16);
                    soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_he_heal.anm"), dead, 1.0f);
                } else {
                    switch (type) {
                    case 1: {
                        int spell;
                        if (enemyInZone(144.0f, 0x7FFF) && !enemyInZone(48.0f, 0x7FFF))
                            spell = eRand() % 3;
                        else
                            spell = eRand() & 1;
                        switch (spell) {
                        case 0: {
                            attack.pad10[0] = 0xFF;
                            attack.pad10[1] = 0x80;
                            attack.pad10[2] = 0;
                            attack.pad10[3] = 0x32;
                            attack.pad18[0] = 0xFF;
                            attack.pad18[1] = 0x80;
                            attack.pad18[2] = 0;
                            attack.pad18[3] = 0x64;
                            int least = skills[57]->evaluateRampAtRank(0, (int)worldDifficulty, this);
                            int most = least + (int)(least * 0.2f * randf(this));
                            int count = skills[57]->evaluateRampAtRank(1, (int)worldDifficulty, this);
                            int reach = skills[57]->evaluateRampAtRank(2, (int)worldDifficulty, this) * 12;
                            float speed = skills[57]->evaluateRampAtRank(3, (int)worldDifficulty, this);
                            short yaw = creatureFindLeadYaw(((GameObject *)enemies.first->object), speed);
                            Point3 way;
                            way.x = icos(yaw) * speed;
                            way.y = isin(yaw) * speed;
                            way.z = 0.0f;
                            new (blockAlloc(sizeof(Sparks))) Sparks(pos + Point3(0.0f, 0.0f, height * 0.5f), way, this, 0, 0, least, most, count, reach);
                            soundPlaySequence((AnimationHeader *)resources[53].anim, this, 1.0f);
                            break;
                        }
                        case 1:
                            attack.pad10[0] = 0xFF;
                            attack.pad10[1] = 0x80;
                            attack.pad10[2] = 0;
                            attack.pad10[3] = 0x32;
                            attack.pad18[0] = 0xFF;
                            attack.pad18[1] = 0x80;
                            attack.pad18[2] = 0;
                            attack.pad18[3] = 0x64;
                            new (blockAlloc(sizeof(FireStorm))) FireStorm((int)worldDifficulty, this, target + Point3(0.0f, 0.0f, 6.0f), skills[7]);
                            break;
                        case 2:
                            addSpell(new (blockAlloc(sizeof(SpellConeOfFire))) SpellConeOfFire((int)worldDifficulty, this, skills[18]));
                            f454 = stunStart + 120;
                            f450 = 1;
                            break;
                        }
                        break;
                    }
                    case 3: {
                        int spell;
                        if (enemyInZone(skills[5]->evaluateRampAtRank(1, (int)worldDifficulty, this) * 12, 0x7FFF))
                            spell = eRand() % 3;
                        else
                            spell = eRand() & 1;
                        switch (spell) {
                        case 0: {
                            attack.pad10[0] = 0xFF;
                            attack.pad10[1] = 0xFF;
                            attack.pad10[2] = 0;
                            attack.pad10[3] = 0x32;
                            attack.pad18[0] = 0xFF;
                            attack.pad18[1] = 0xFF;
                            attack.pad18[2] = 0;
                            attack.pad18[3] = 0x64;
                            short yaw = creatureFindLeadYaw(((GameObject *)enemies.first->object), 350.0f);
                            new (blockAlloc(sizeof(DiseaseBolt))) DiseaseBolt(yaw, (int)worldDifficulty, pos + Point3(0.0f, 0.0f, height * 0.5f), this, skills[4]);
                            break;
                        }
                        case 1:
                            attack.pad10[0] = 0;
                            attack.pad10[1] = 0xFF;
                            attack.pad10[2] = 0;
                            attack.pad10[3] = 0x32;
                            attack.pad18[0] = 0;
                            attack.pad18[1] = 0xFF;
                            attack.pad18[2] = 0;
                            attack.pad18[3] = 0x64;
                            new (blockAlloc(sizeof(PoisonRain)))
                                PoisonRain((int)worldDifficulty, this, target, skills[24], (AnimationHeader *)resources[56].anim);
                            break;
                        case 2:
                            attack.pad10[0] = 0xFF;
                            attack.pad10[1] = 0xFF;
                            attack.pad10[2] = 0;
                            attack.pad10[3] = 0x32;
                            attack.pad18[0] = 0xFF;
                            attack.pad18[1] = 0xFF;
                            attack.pad18[2] = 0;
                            attack.pad18[3] = 0x64;
                            addSpell(new (blockAlloc(sizeof(SpellDiseaseShield))) SpellDiseaseShield((int)worldDifficulty, this, skills[5]));
                            break;
                        }
                        break;
                    }
                    case 5: {
                        int spell = eRand() & 3;
                        switch (spell) {
                        case 0: {
                            attack.pad10[0] = 0;
                            attack.pad10[1] = 0x80;
                            attack.pad10[2] = 0xFF;
                            attack.pad10[3] = 0x32;
                            attack.pad18[0] = 0;
                            attack.pad18[1] = 0x80;
                            attack.pad18[2] = 0xFF;
                            attack.pad18[3] = 0x96;
                            short yaw = creatureFindLeadYaw(((GameObject *)enemies.first->object), 350.0f);
                            new (blockAlloc(sizeof(ShockOfFrost))) ShockOfFrost(pos + Point3(0.0f, 0.0f, height * 0.5f), yaw, (int)worldDifficulty, this, skills[23]);
                            break;
                        }
                        case 1: {
                            attack.pad10[0] = 0;
                            attack.pad10[1] = 0x80;
                            attack.pad10[2] = 0xFF;
                            attack.pad10[3] = 0x32;
                            attack.pad18[0] = 0;
                            attack.pad18[1] = 0x80;
                            attack.pad18[2] = 0xFF;
                            attack.pad18[3] = 0x96;
                            int damage = skills[58]->evaluateRampAtRank(0, (int)worldDifficulty, this);
                            int radius = skills[58]->evaluateRampAtRank(1, (int)worldDifficulty, this) * 12;
                            int frames = skills[58]->evaluateRampAtRank(2, (int)worldDifficulty, this) * 60;
                            float speed = skills[58]->evaluateRampAtRank(3, (int)worldDifficulty, this);
                            Point3 way;
                            way.x = icos(heading) * speed;
                            way.y = isin(heading) * speed;
                            way.z = 0.0f;
                            new (blockAlloc(sizeof(FrostStormSpell))) FrostStormSpell(target, frames, radius, damage, this, way);
                            break;
                        }
                        case 2: {
                            attack.pad10[0] = 0xFF;
                            attack.pad10[1] = 0x80;
                            attack.pad10[2] = 0;
                            attack.pad10[3] = 0x32;
                            attack.pad18[0] = 0xFF;
                            attack.pad18[1] = 0x80;
                            attack.pad18[2] = 0;
                            attack.pad18[3] = 0x64;
                            int least = skills[57]->evaluateRampAtRank(0, (int)worldDifficulty, this);
                            int most = least + (int)(least * 0.2f * randf(this));
                            int count = skills[57]->evaluateRampAtRank(1, (int)worldDifficulty, this);
                            int reach = skills[57]->evaluateRampAtRank(2, (int)worldDifficulty, this) * 12;
                            float speed = skills[57]->evaluateRampAtRank(3, (int)worldDifficulty, this);
                            short yaw = creatureFindLeadYaw(((GameObject *)enemies.first->object), speed);
                            Point3 way;
                            way.x = icos(yaw) * speed;
                            way.y = isin(yaw) * speed;
                            way.z = 0.0f;
                            new (blockAlloc(sizeof(Sparks))) Sparks(pos + Point3(0.0f, 0.0f, height * 0.5f), way, this, 0, 0, least, most, count, reach);
                            soundPlaySequence((AnimationHeader *)resources[53].anim, this, 1.0f);
                            break;
                        }
                        case 3:
                            attack.pad10[0] = 0xFF;
                            attack.pad10[1] = 0x80;
                            attack.pad10[2] = 0;
                            attack.pad10[3] = 0x32;
                            attack.pad18[0] = 0xFF;
                            attack.pad18[1] = 0x80;
                            attack.pad18[2] = 0;
                            attack.pad18[3] = 0x64;
                            new (blockAlloc(sizeof(FireStorm))) FireStorm((int)worldDifficulty, this, target + Point3(0.0f, 0.0f, 6.0f), skills[7]);
                            break;
                        }
                        break;
                    }
                    }
                }
            }
            turnToFace(0, target);
        }
        if (stunStart >= f454) {
            f450 = 0;
            terminateSpell(typeid(SpellConeOfFire));
        }
        if (f100 <= 0) {
            f450 = 0;
            terminateSpell(typeid(SpellConeOfFire));
            setState(3);
        } else if (!(animation.status & 8)) {
            f100 = f100 - 1;
            if (f458 < stunStart && enemyInZone(72.0f, 0x7FFF)) {
                f450 = 0;
                terminateSpell(typeid(SpellConeOfFire));
                setState(15);
            }
        }
        break;
    case 8:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (!(animation.status & 0x10))
            setState(3);
        break;
    case 9:
        if (stunEnd < stunStart)
            setState(3);
        break;
    case 10:
        move2(Point3(0.0f, 0.0f, 0.0f));
        if (animation.status & 0x80)
            objectRemoveFromRunList(this);
        break;
    }
}
