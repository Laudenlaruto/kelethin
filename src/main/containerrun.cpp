// Container::msg_run (main/Container), on its own.
#include "gameobject.h"
#include "particle.h"
#include "light.h"
#include "net.h"
#include "vec.h"
#include "insphere.h"

extern float worldDifficulty;
extern char levelName[];        // (the short name of the level at 0x51)
extern ParticleDef fuseParticle asm("fuseParticle_007D7720");
extern ParticleDef smokeParticle asm("smokeParticle_007D7770");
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

// Its pieces fly off: a prop for every chunk of its broken model (for every second one unless bit 9 of contents is set).
#define BREAK_UP(FLAGS) \
    { \
        char *broken = (char *)lumpFindResource(lumpName, brokenModel); \
        for (int i = 0; i < broken[0x12]; i = contents & 0x200 ? i + 1 : i + 2) \
            new (blockAlloc(sizeof(PhProp))) PhProp(pos, lumpName, brokenModel, brokenTexture, 1 << i, FLAGS, 0, 1.0f); \
    }

// A container that was pushed slides on (and stirs the water it stands in). One that was broken (state) goes to pieces: a barrel of powder
// (bit 2 of contents) burns for fuseLeft frames first and then explodes; another may leave gold, arrows or potions.
void Container::msg_run()
{
    Point3 delta(pushVel.x, pushVel.y, 0.0f);
    genericMove(delta, 0);
    if (inWater) {
        if (pushVel.x * pushVel.x + pushVel.y * pushVel.y > 0.001f) {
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
    pushVel.x *= 0.86f;
    pushVel.y *= 0.86f;
    if (!state) {
        if (pushVel.x * pushVel.x + pushVel.y * pushVel.y < 0.01f)
            objectRemoveFromRunList(this);
    } else if (contents & 4) {
        if (fuseLeft > 0) {
            if (fuseLeft == 180)
                fuseSound = soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "expl_fuse.anm"), this, 1.0f);
            fuseLeft--;
            state = 2;
            if (fuseLeft <= 0) {
                gameSetCameraShake(10.0f, false);
                state = 1;
            }
            Point3 at;
            modelGetCharAttachmentPos(model, pos, heading, 0, 0, &at, 0, 1.0f);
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
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "crsh_barrel.anm"), this, 1.0f);
            makeExplosion(e, 2.0f);
            objectRadialDamage(this, pos, (int)((worldDifficulty - 2.0f) * 20.0f + 15.0f), 40.0f, 180.0f, 0x40800, 0, 0);
            Point3 q(pos.x, pos.y, pos.z + 1.0f);
            floorAdd(q, eRand(), 48.0f, 9, 0);
            new (blockAlloc(sizeof(LightEffect))) LightEffect(pos, 128.0f, 100.0f, 78.0f, -32.0f, 0.0f, 0.0f, 0.0f, 0.0f, 168.0f, 60.0f, 1.0f, 0.35f);
            BREAK_UP(534)
            soundStopSound(fuseSound);
            delete this;
        }
    } else if (contents & 1) {
        if (state == 1) {
            if (strcmp(levelName + 0x51, "tutor") != 0 && !(contents & 0x20)) {
                eRand();        // (retail calls it here, 0x21821C, and does not use what it gives)
                new (blockAlloc(sizeof(Gold))) Gold(pos, (int)((float)(int)(eRand() & 3) * gameTreasureRamp()) + 1);
                if ((int)eRand() < 7500) {
                    item::description d;
                    int limit = 10000;
                    int n = eRand();
                    if (n < 63000)
                        n = 1;
                    else if (n < 65500)
                        n = 2;
                    else
                        n = 3;
                    if (strstr(levelName + 0x51, "tower")) {
                        n += 2;
                        limit = 30000;
                    }
                    int roll = eRand();
                    for (int i = 0; i < n; i++) {
                        if (roll < limit)
                            item::create("arrows", &d, -1, 0);
                        else
                            item::makeRandomPotion(&d);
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
            char name[64];
            if (contents & 0x100) {
                sprintf(name, "crsh_barrel.anm");
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
            } else if (contents & 0x40) {
                sprintf(name, "crsh_claypot.anm");
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
            } else if (contents & 0x80) {
                sprintf(name, "crsh_crate.anm");
                soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
            }
            for (int i = 0; i < 6; i++) {
                float x = (float)((int)eRand() % (int)(radius + radius)) - radius;
                float y = (float)((int)eRand() % (int)(radius + radius)) - radius;
                float z = (float)((int)eRand() % (int)height);
                Point3 at = pos + Point3(x, y, z);
                addEffect(contents & 0x400 ? 8 : 2, at);
            }
            BREAK_UP(526)
            delete this;
        }
    }
}
