// AutoContainer::msg_run (main/AutoProp), on its own.
#include "autoprop.h"
#include "gameobject.h"
#include "model.h"
#include "particle.h"
#include "light.h"
#include "net.h"
#include "vec.h"
#include "insphere.h"

extern int levelFlags;
extern char levelName[];        // (the short name of the level at 0x51)
extern ParticleDef fuseParticle asm("fuseParticle_007D7950");
extern ParticleDef smokeParticle asm("smokeParticle_007D79A0");
extern "C" char *strstr(const char *a, const char *b);
int strcmp(const char *a, const char *b);
float gameTreasureRamp();
void makeExplosion(Point3 at, float size);
void floorAdd(Point3 pos, short heading, float size, int a, int b);
void addEffect(int kind, Point3 pos);
void gameSetCameraShake(float strength, bool a);
void soundStopSound(int id);
void modelGetCharAttachmentPos(_modelHeader *m, Point3 at, short heading, AnimationState *anim, int n, Point3 *pos,
                               Point3 *dir, float scale);
void objectRadialDamage(GameObject *source, Point3 pos, int maxDamage, float inner, float outer, int kind, int minDamage,
                        int flags);

static inline int minimum(int a, int b) { return a < b ? a : b; }

// As Container::msg_run (containerrun.cpp): a pushed one slides on and stirs the water. A broken one (state 1) goes to pieces, and is gone for good
// (state 4); one full of powder (bit 2 of `contents`) burns for fuse frames first and then explodes. It may leave gold, arrows, a potion or treasure.
void AutoContainer::msg_run()
{
    if (state == 4)
        return;
    if (!(contents & 8)) {
        Point3 delta(velX, velY, 0.0f);
        genericMove(delta, 0);
    }
    if (inWater) {
        if (velX * velX + velY * velY > 0.001f) {
            if (!worldPerturbWater(world, pos, 300.0f, 12.0f))
                inWater = 0;
        } else {
            if (!worldCheckForWater(world, pos, 12.0f, 0))
                inWater = 0;
        }
    } else if (!(frameNm & 7)) {
        if (worldCheckForWater(world, pos, 12.0f, 0)) {
            inWater = 1;
            char name[64];
            sprintf(name, "foly_wtrsplash_sml%d.anm", eRand() % 1 + 1);
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 0.3f);
            worldPerturbWater(world, pos, 1000.0f, 24.0f);
        }
    }
    velX *= 0.86f;
    velY *= 0.86f;
    if (!state) {
        if (velX * velX + velY * velY < 0.01f)
            objectRemoveFromRunList(this);
    } else if (contents & 4) {
        if (fuse > 0) {
            if (fuse == 180)
                fuseSound = soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "expl_fuse.anm"), this, 1.0f);
            fuse--;
            state = 2;
            if (fuse <= 0) {
                gameSetCameraShake(10.0f, false);
                state = 1;
            }
            Point3 at;
            modelGetCharAttachmentPos(model, pos, heading - 0x4000, 0, 0, &at, 0, 1.0f);
            Point3 v;
            inSphere(this, &v);
            if (v.z < 0.0f)
                v.z = -v.z;
            v *= 5.0f;
            v.z *= 5.0f;
            P_AddParticle(&fuseParticle, &at, &v, 0.0f);
            inSphere(this, &v);
            if (v.z < 0.0f)
                v.z = -v.z;
            v *= 1.28f;
            v.z *= 24.72f;
            P_AddParticle(&smokeParticle, &at, &v, 0.0f);
        } else if (state == 1) {
            Point3 e(pos.x, pos.y, pos.z + 14.7f);
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "expl_sweeten.anm"), this, 1.0f);
            char name[64];
            if (material == 0) {
                sprintf(name, "crsh_barrel.anm");
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
            } else if (material == 1) {
                sprintf(name, "crsh_claypot.anm");
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
            } else if (material == 2) {
                sprintf(name, "crsh_basket.anm");
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
            }
            makeExplosion(e, (unsigned char)c28 > 36 ? 4.0f : 2.0f);
            int dmg = 15;
            if (levelFlags & 0x10000)
                dmg = 60;
            if (levelFlags & 0x8000)
                dmg = 220;
            if (strcmp(levelName + 0x51, "cellar1") == 0)
                dmg = 4;
            if (gameDifficulty == 2)
                dmg *= 3;
            else if (gameDifficulty == 3)
                dmg *= 6;
            objectRadialDamage(this, pos, dmg, 40.0f, (float)((unsigned char)c28 * 3), 0x40800, 0, 0);
            Point3 q(pos.x, pos.y, pos.z + 1.0f);
            floorAdd(q, eRand(), (float)minimum((unsigned char)c28 * 2, 96), 9, 0);
            new (blockAlloc(sizeof(LightEffect))) LightEffect(pos, 128.0f, 100.0f, 78.0f, -32.0f, 0.0f, 0.0f, 0.0f, 0.0f, (float)minimum(300, (unsigned char)c28 * 4), (float)(unsigned char)c28, 1.0f, 0.35f);
            bool few = false;
            if (findTagString("reduceCarnage", 0))
                few = findTagInt("reduceCarnage", 0) != 0;
            for (int i = 0; brokenModel && i < brokenModel->nmParts; i++) {
                if (!few || (unsigned short)(eRand() & 1)) {
                    PhProp *p = new (blockAlloc(sizeof(PhProp))) PhProp(pos, lumpName, vifName, texName, 1L << i, 534, 0, 1.0f);
                    if (p && !(eRand() & 7))
                        p->setOnFire(1);
                }
            }
            soundStopSound(fuseSound);
            delete this;
        }
    } else if (contents & 1) {
        if (state == 1) {
            char name[64];
            if (material == 0) {
                sprintf(name, "crsh_barrel.anm");
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
            } else if (material == 1) {
                sprintf(name, "crsh_claypot.anm");
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
            } else if (material == 2) {
                sprintf(name, "crsh_basket.anm");
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
            }
            for (int i = 0; i < 6; i++) {
                float x = (float)((int)eRand() % (int)(radius + radius)) - radius;
                float y = (float)((int)eRand() % (int)(radius + radius)) - radius;
                float z = (float)((int)eRand() % (int)height);
                Point3 at = pos + Point3(x, y, z);
                addEffect(contents & 0x400 ? 8 : 2, at);
            }
            for (int i = 0; brokenModel && i < brokenModel->nmParts; i = contents & 0x200 ? i + 1 : i + 2)
                new (blockAlloc(sizeof(PhProp))) PhProp(pos, lumpName, vifName, texName, 1 << i, 526, 0, 1.0f);
            state = 4;
            flags = 0x4003;
            if (eRand() < 24000)
                new (blockAlloc(sizeof(Gold))) Gold(pos, (int)((float)(int)(eRand() & 3) * gameTreasureRamp()) + 1);
            if ((int)eRand() < 9000) {
                item::description d;
                int n = eRand();
                if (n < 63000)
                    n = 1;
                else if (n < 65500)
                    n = 2;
                else
                    n = 3;
                int roll = eRand();
                for (int i = 0; i < n; i++) {
                    int dropped = 0;
                    if (roll < 10000) {
                        item::create("arrows", &d, -1, 0);
                    } else if (roll < 25000) {
                        item::makeRandomPotion(&d);
                    } else {
                        dropped = 1;
                        item::dropTreasure(pos, heading, 36.0f, 2.0f, 0.0f, 0.0f, 1.5f, 1.0f, 0, 0);
                        item::dropTreasure(pos, heading, 36.0f, 2.0f, 0.0f, 0.0f, 2.5f, 0.01f, 0, 0);
                        item::dropTreasure(pos, heading, 36.0f, 2.0f, 0.0f, 0.0f, 3.5f, 0.001f, 0, 0);
                        item::dropTreasure(pos, heading, 36.0f, 2.0f, 0.0f, 0.0f, 4.5f, 0.0001f, 0, 0);
                    }
                    if (!dropped) {
                        PhProp *p = new (blockAlloc(sizeof(PhProp))) PhProp(pos + Point3(0.0f, 0.0f, 12.0f), "equipmnt.lmp", item::globalItem[item::getProxyMeshId(&d)].name0,
                                           item::globalItem[item::getProxyMeshId(&d)].name1, 1, 0x441, &d, 1.0f);
                        if (p) {
                            int a = ((int)eRand() & 0x3FFF) - 0x2000;
                            Point3 v(icos(heading + a), isin(heading + a), 0.0f);
                            p->speed.x = v.x * 24.0f;
                            p->speed.y = v.y * 24.0f;
                            p->initStuff(0x441);
                        }
                    }
                }
            }
        }
    }
}
