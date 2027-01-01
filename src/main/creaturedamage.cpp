// Creature::newDamageHandler (main/Creature), on its own.
#include "net.h"
#include "gameobject.h"
#include "creature.h"
#include "resource.h"
#include "vec.h"

void sendAlertMessage(int kind, float radius, Point3 at, GameObject *who);
void disintegrationEffect(GameObject *o, _modelHeader *model, AnimationState *anim, Point3 at, short heading, float scale, float height, int kind);
void fxCreatureToIce(_modelHeader *model, AnimationState *anim, Point3 at, short heading, FxCreatureState *state, float radius, float scale, float height);
void floorAdd(Point3 at, short heading, float size, int kind, int a);
void modelGetCharAttachmentPos(_modelHeader *model, Point3 at, short heading, AnimationState *anim, int which, Point3 *out, Point3 *dir, float scale);
int gameCheckPlayerAlive();
void givePlayerExperience(int player, int amount);
int playerGetSkillRank(int player, int skill);
extern "C" int sprintf(char *, const char *, ...);
extern "C" float powf(float, float);
extern int g_BloodLevel;
extern unsigned int asyncRandState;
extern ParticleDef trailParticleSpark asm("trailParticleSpark_004E2080");

#include "skill.h"
extern SkillLifeTap *skills[];          // skills[59]: life tap

// The next random number that the players do not share, 0 to 65535.
inline int asyncRand()
{
    asyncRandState = asyncRandState * 0x19660D + 0x3C6EF35F;
    return asyncRandState >> 16;
}

// A direction by chance: a point of the unit ball.
inline Point3 asyncRandomInBall()
{
    float x, y, z;
    do {
        x = asyncRand() * (1.0f / 65536.0f) * 2.0f - 1.0f;
        y = asyncRand() * (1.0f / 65536.0f) * 2.0f - 1.0f;
        z = asyncRand() * (1.0f / 65536.0f) * 2.0f - 1.0f;
    } while (x * x + y * y + z * z > 1.0f);
    Point3 v;
    v.z = z;
    v.y = y;
    v.x = x;
    return v;
}

// The same with the chance of an object.
inline void randomInBall(GameObject *o, Point3 *p)
{
    do {
        p->x = (int)o->eRand() * (1.0f / 65536.0f) * 2.0f - 1.0f;
        p->y = (int)o->eRand() * (1.0f / 65536.0f) * 2.0f - 1.0f;
        p->z = (int)o->eRand() * (1.0f / 65536.0f) * 2.0f - 1.0f;
    } while (p->x * p->x + p->y * p->y + p->z * p->z > 1.0f);
}

// Deals with the damage that came in since the last frame: blood, splinters or sparks by what the creature is made of; when it was too much it dies, to
// ashes, to ice or in pieces, and the players get their experience; else it may stagger.
void Creature::newDamageHandler(_modelHeader *model)
{
    if (damageTaken > 0.0f) {
        if (nmPlayers == 1)
            sendAlertMessage(0, 600.0f, pos, this);
        damageTaken = 0.0f;
        if (state == 10)
            return;
        flags |= 0x100;
        if (hurtFlags & 0xD) {
            int minX = 0, minY = 0, minZ = 0, maxX = 0, maxY = 0, maxZ = 0;
            Point3 where;
            if (model)
                modelGetBoundingBox(model, -1, &minX, &minY, &minZ, &maxX, &maxY, &maxZ);
            if (radius >= 25.0f)
                where = Point3(pos.x + icos(hurtDir + 0x7FFF) * (radius * 0.75f), pos.y + isin(hurtDir + 0x7FFF) * (radius * 0.75f), pos.z + 36.0f);
            else
                where = Point3(pos.x, pos.y, pos.z + 36.0f);
            if (maxZ < 36 && maxZ - minZ > 0)
                where.z = pos.z + (maxZ - minZ) / 2 + 12.0f;
            if (flash.flashRed > 0.0f || (flags64 & 0x4000)) {
                addEffect(10, where);
            } else if (flags64 & 0x8000) {
                addEffect(11, where);
            } else if (flags64 & 0x10000) {
                addEffect(2, where);
            } else if (flags64 & 0x20000) {
                char name[64];
                Point3 mid, left, right;
                sprintf(name, "hit_mtlplate_bludg_med.anm");
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
                modelGetCharAttachmentPos(model, pos, heading, &animation, 0, &left, 0, 1.0f);
                modelGetCharAttachmentPos(model, pos, heading, &animation, 1, &right, 0, 1.0f);
                mid.x = (left.x + right.x) * 0.5f;
                mid.y = (left.y + right.y) * 0.5f;
                mid.z = (left.z + right.z) * 0.5f;
                Point3 way;
                way.x = icos(heading) * 10.0f;
                way.y = isin(heading) * 10.0f;
                way.z = 10.0f;
                for (int i = 0; i < 50; i++) {
                    Point3 more;
                    randomInBall(this, &more);
                    more.x *= 5.0f;
                    more.y *= 5.0f;
                    more.z *= 5.0f;
                    way += more;
                    P_AddParticle(&trailParticleSpark, &mid, &way, 0.0f);
                }
            } else if (flags64 & 0x2000) {
                addEffect(3, where);
                new (blockAlloc(sizeof(GutChunk))) GutChunk(where, 2, 5, 1.0f);
                if (eRand() % 3 == 0)
                    new (blockAlloc(sizeof(GutChunk))) GutChunk(where, 2, 5, 1.0f);
                if (hitPoints <= 0.0f && eRand() % 3 == 0)
                    new (blockAlloc(sizeof(GutChunk))) GutChunk(where, 2, 5, 1.0f);
            } else if (flags64 & 0x1000) {
                addEffect(9, where);
                new (blockAlloc(sizeof(GutChunk))) GutChunk(where, 2, 3, 1.0f);
                if (eRand() % 3 == 0)
                    new (blockAlloc(sizeof(GutChunk))) GutChunk(where, 2, 3, 1.0f);
                if (hitPoints <= 0.0f && eRand() % 3 == 0)
                    new (blockAlloc(sizeof(GutChunk))) GutChunk(where, 2, 3, 1.0f);
            } else if ((g_BloodLevel > 0 || netNetworkMode) && (flags64 & 0x40000)) {
                addEffect(0, where);
                new (blockAlloc(sizeof(GutChunk))) GutChunk(where, 2, 1, 1.0f);
                if (eRand() % 3 == 0) {
                    new (blockAlloc(sizeof(GutChunk))) GutChunk(where, 2, 1, 1.0f);
                    if (eRand() % 3 == 0)
                        new (blockAlloc(sizeof(GutChunk))) GutChunk(where, 2, 0, 1.0f);
                }
                if (hitPoints <= 0.0f && eRand() % 3 == 0)
                    new (blockAlloc(sizeof(GutChunk))) GutChunk(where, eRand() % 3 + 1, 0, 1.0f);
            }
        }
        if (hitPoints <= 0.0f) {
            flags |= 9;
            if (flash.burnTime > 1.0f)
                flash.burnTime = 1.0f;
            if (flash.flashRed > 1.0f)
                flash.flashRed = 1.0f;
            if (flash.shockTime > 1.0f)
                flash.shockTime = 1.0f;
            if (flash.flashBlue > 1.0f)
                flash.flashBlue = 1.0f;
            if (flash.flashGlow > 1.0f)
                flash.flashGlow = 1.0f;
            if ((hurtFlags & 0x20) || flash.burnTime > 1.0f) {
                flags |= 0x2000000;
            } else if ((hurtFlags & 0x10) && model) {
                disintegrationEffect(this, model, &animation, pos, heading, speedScale, bodyOffset, 0);
            } else if ((hurtFlags & 0x2000000) && model) {
                disintegrationEffect(this, model, &animation, pos, heading, speedScale, bodyOffset, 1);
            } else if (!(flags64 & 0x20000000) && flash.flashRed > 0.0f && model && !(eRand() & 7)) {
                fxCreatureToIce(model, &animation, pos, heading, &fx, radius, speedScale, bodyOffset);
                flags |= 0x4002;
                flags64 |= 0x20000000000LL;
            } else if (!(flags64 & 0x20000000) && (hurtFlags & 0x800) && (hurtFlags & 0x40000)
                && ((flags64 & 0x3000) || ((g_BloodLevel > 0 || netNetworkMode) && (flags64 & 0x40000)))) {
                Point3 at(pos.x, pos.y, pos.z);
                if (g_BloodLevel > 0) {
                    if (flags64 & 0x1000)
                        floorAdd(at, asyncRand(), 44.0f, (asyncRand() & 1) + 7, 0);
                    else if (flags64 & 0x2000)
                        floorAdd(at, asyncRand(), 44.0f, (asyncRand() & 1) + 4, 0);
                    else
                        floorAdd(at, asyncRand(), 44.0f, (asyncRand() & 1) + 1, 0);
                    for (int i = 0; i < 3; i++) {
                        Point3 spot = asyncRandomInBall();
                        spot *= 10.0f;
                        spot += at + Point3(0.0f, 0.0f, 36.0f);
                        if (flags64 & 0x1000)
                            addEffect(9, spot);
                        else if (flags64 & 0x2000)
                            addEffect(3, spot);
                        else
                            addEffect(1, spot);
                    }
                }
                for (int i = 0; i < 2; i++) {
                    GutChunk *g;
                    if (flags64 & 0x1000)
                        g = new (blockAlloc(sizeof(GutChunk))) GutChunk(at, eRand() % 3, 2, 1.0f);
                    else if (flags64 & 0x2000)
                        g = new (blockAlloc(sizeof(GutChunk))) GutChunk(at, eRand() % 3, 5, 1.0f);
                    else
                        g = new (blockAlloc(sizeof(GutChunk))) GutChunk(at, eRand() % 3, 0, 1.0f);
                    if (g) {
                        float speed = (int)eRand() * (1.0f / 65536.0f) * 80.0f + 20.0f;
                        short dir = eRand() % 16000 - 8000;
                        g->speed.x = g->speed.x * 0.3f + icos(hurtDir + dir) * speed;
                        g->speed.y = g->speed.y * 0.3f + isin(hurtDir + dir) * speed;
                        g->initStuff(18);
                    }
                }
                for (int i = 0; i < 4; i++) {
                    GutChunk *g;
                    if (flags64 & 0x1000)
                        g = new (blockAlloc(sizeof(GutChunk))) GutChunk(at, eRand() % 3, 2, 1.0f);
                    else if (flags64 & 0x2000)
                        g = new (blockAlloc(sizeof(GutChunk))) GutChunk(at, eRand() % 3, 5, 1.0f);
                    else
                        g = new (blockAlloc(sizeof(GutChunk))) GutChunk(at, eRand() % 3, 1, 1.0f);
                    if (g) {
                        float speed = (int)eRand() * (1.0f / 65536.0f) * 50.0f + 10.0f;
                        short dir = eRand() % 40000 - 20000;
                        g->speed.x = g->speed.x * 0.3f + icos(hurtDir + dir) * speed;
                        g->speed.y = g->speed.y * 0.3f + isin(hurtDir + dir) * speed;
                        g->initStuff(18);
                    }
                }
                flags |= 0x4002;
                flags64 |= 0x20000000000LL;
            }
            if (hurtFlags & 0x40000)
                slideSpeed = 100.0f;
            else if (hurtFlags & 0x80000)
                slideSpeed = 150.0f;
            else if (hurtFlags & 0x100000)
                slideSpeed = 200.0f;
            else if (hurtFlags & 0x200000)
                slideSpeed = 312.5f;
            setState(10);
            flags |= 0x2000;
            if (findTagInt("Dead", 0)) {
                animSetToEndFullyBlended(&animation);
            } else {
                int levels = 0;
                for (int i = 0; i < nmPlayers; i++)
                    levels += player[i].level;
                int worth = (int)powf(statD / levels, 1.4f);
                int killer = -1;
                if (hurtBy.first) {
                    if (player[0].creature == hurtBy.first->object) {
                        killer = 0;
                    } else if (nmPlayers >= 2) {
                        for (int i = 1; i < nmPlayers; i++) {
                            if (player[i].creature == hurtBy.first->object)
                                killer = i;
                        }
                    }
                }
                float chance = skills[59]->getChance(playerGetSkillRank(killer, 59));
                if ((int)eRand() % 65536 < chance * 65536.0f)
                    new (blockAlloc(sizeof(OniBall))) OniBall(pos, heading, this, 0);
                int share = (int)(worth * 0.75f);
                if (gameCheckPlayerAlive() >= 2) {
                    for (int i = 0; i < nmPlayers; i++) {
                        float part = 0.5f;
                        if (killer != -1)
                            part = killer == i ? 0.6f : 0.4f;
                        if (player[i].hp > 0.0f) {
                            givePlayerExperience(i, (int)(share * part));
                            if (!player[i].charClass && killer == i) {
                                player[i].energy.current += maxHitPoints * 0.033333332f;
                                if (player[i].energy.current > player[i].energy.max)
                                    player[i].energy.current = player[i].energy.max;
                            }
                        }
                    }
                } else {
                    for (int i = 0; i < nmPlayers; i++) {
                        if (player[i].hp > 0.0f) {
                            givePlayerExperience(i, share);
                            if (!player[i].charClass) {
                                player[i].energy.current += maxHitPoints * 0.033333332f;
                                if (player[i].energy.current > player[i].energy.max)
                                    player[i].energy.current = player[i].energy.max;
                            }
                        }
                    }
                }
            }
        } else if (state != 10) {
            if (hurtFlags & 0x40000)
                slideSpeed = 100.0f;
            else if (hurtFlags & 0x80000)
                slideSpeed = 150.0f;
            else if (hurtFlags & 0x100000)
                slideSpeed = 225.0f;
            else if (hurtFlags & 0x200000)
                slideSpeed = 375.0f;
            if (!(hurtFlags & 0x400000)) {
                if (((flags64 & 0x400) && eRand() % 3 != 0 && state != 8) || (eRand() % 3 == 0 && state != 8))
                    setState(8);
                else if ((hurtFlags & 0x4000000) && state != 8)
                    setState(8);
            }
        }
        hurtFlags = 0;
    } else if (state != 10) {
        if (hurtFlags & 0x40000)
            slideSpeed = 50.0f;
        else if (hurtFlags & 0x80000)
            slideSpeed = 75.0f;
        else if (hurtFlags & 0x100000)
            slideSpeed = 100.0f;
        else if (hurtFlags & 0x200000)
            slideSpeed = 156.25f;
        if (hurtFlags == 0x2000) {
            if (eRand() % 3 == 0 && state != 8)
                setState(8);
            else if ((hurtFlags & 0x4000000) && state != 8)
                setState(8);
        }
        hurtFlags = 0;
    }
    hurtFlags = 0;
}
