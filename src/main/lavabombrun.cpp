// LavaBomb::msg_run (main/LavaMonster), on its own.
#define LAVABOMB_RUN            // its declaration in lavamonster.h
#include "gameobject.h"
#include "creature.h"
#include "lavamonster.h"
#include "insphere.h"
#include "vec.h"

void *blockAlloc(int size);
void addEffect(int kind, Point3 at);
float worldFindPointHeight(_worldHeader *w, Point3 at);
extern _worldHeader *world;
extern ParticleDef lavamonsterParticle1, lavamonsterParticle2;

// The bomb falls and tumbles and sheds sparks; where it hits it bursts into sparks and six pieces of lava, which keep some of its way.
void LavaBomb::msg_run()
{
    int i;
    Point3 at, v;
    f1C4 -= 2000;
    velocity.z -= 8.9999991f;
    for (i = 0; i < 7; i++) {
        at = randomPoint(this);
        at *= radius;
        at += pos;
        inSphere(this, &v);
        v *= 10.0f;
        v.z *= 10.0f;
        P_AddParticle(&lavamonsterParticle1, &at, &v, 0.0f);
    }
    for (i = 0; i < 1; i++) {
        at = randomPoint(this);
        at *= radius;
        at += pos;
        inSphere(this, &v);
        v *= 10.0f;
        v.z *= 10.0f;
        P_AddParticle(&lavamonsterParticle2, &at, &v, 0.0f);
    }
    int hit = move(velocity);
    if (hit) {
        endFrame = 0;
        if (f1C8)
            soundPlaySequence(f1C8, this, 1.0f);
        for (i = 0; i < 250; i++) {
            at = randomPoint(this);
            at *= radius;
            at += pos;
            inSphere(this, &v);
            v *= 30.0f;
            P_AddParticle(&lavamonsterParticle1, &at, &v, 0.0f);
        }
        if (hit == 2) {
            if (result)
                addEffect(2, pos);
            else
                addEffect(2, pos);
        } else if (hit == 1) {
            Point3 ground = pos;
            ground.z = worldFindPointHeight(world, pos) + 5.0f;
            addEffect(2, ground);
        }
        for (int i = 1; i < 7; i++) {
            char *lump = "lavabst.lmp";
            PhProp *p = new (blockAlloc(sizeof(PhProp))) PhProp(pos, lump, "lavarock.vif", "lavarock.tex", 1 << i, 0x112, 0, 1.0f);
            if (p) {
                p->speed.x = p->speed.x * 0.3f + velocity.x * 0.3f;
                p->speed.y = p->speed.y * 0.3f + velocity.y * 0.3f;
                p->speedZ *= 0.6f;
                p->initStuff(0x112);
            }
        }
    }
    if (frameNm >= endFrame)
        delete this;
}
