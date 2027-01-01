// ShockOfFrost::msg_run (unit main/SkillShockOfFrost), on its own.
#include "gameobject.h"
#include "creature.h"
#include "insphere.h"
#include "list.h"
#include "light.h"
#include "math3d.h"
#include "vec.h"

float icos(int a);
float isin(int a);
void objectAddToRunList(GameObject *o);
void *blockAlloc(int n);
void matMakeTransYaw(Matrix34 *m, Point3 at, short yaw);
extern int frameNm;
extern ParticleDef shockoffrostParticle1;
extern ParticleDef shockoffrostParticle2;
extern ParticleDef shockoffrostParticle3;

#include "skillobjects.h"

// A shard that flies along its heading at 350 a second for a second. Inlined here; its out-of-line copy is in frostshardctor.cpp.
inline FrostShard::FrostShard(Point3 at, short h, int rank, GameObject *caster, Skill *sk, GameObject *tg) : Projectile(at, caster, 0)
{
    if (caster)
        listOnewayLink(&source, LINKS(caster), caster);
    this->rank = rank;
    heading = h;
    vel = Point3(icos(heading) * 350.0f, isin(heading) * 350.0f, 0.0f);
    stop = frameNm + 60;
    skill = sk;
    target = tg;
    hit = 0;
    objectAddToRunList(this);
}

// Flies on with ice sparks around it. When it hits the ground, has hurt something and flies into something else, or its time is
// over, it breaks into chunks of ice and as many shards as the skill's rank gives, which fly off where there is room.
void ShockOfFrost::msg_run()
{
    Point3 v, p;
    Matrix34 m;
    *(Point3 *)&light.x = pos;
    lightUpdatePosition(&light);
    matMakeTransYaw(&m, pos, heading - 0x7FFF);
    spark1.x = 0.0f;
    spark1.y = icos(frameNm * 4000) * 6.0f;
    spark1.z = isin(frameNm * 4000) * 6.0f;
    spark2.x = 0.0f;
    spark2.y = -icos(frameNm * 4000) * 6.0f;
    spark2.z = -isin(frameNm * 4000) * 6.0f;
    matTransform(&spark1, &m, &spark1);
    matTransform(&spark2, &m, &spark2);
    for (int i = 0; i < 30; i++) {
        inSphere(this, &p);
        p *= 9.036942f;
        p.x += icos(heading) * 12.0f;
        p.y += isin(heading) * 12.0f;
        p += pos;
        inSphere(this, &v);
        v *= 31.198206f;
        P_AddParticle(&shockoffrostParticle1, &p, &v, 0.0f);
    }
    for (int i = 0; i < 20; i++) {
        inSphere(this, &p);
        p *= 6.999897f;
        p.x += icos(heading) * 12.0f;
        p.y += isin(heading) * 12.0f;
        p += pos;
        inSphere(this, &v);
        v *= 16.000006f;
        P_AddParticle(&shockoffrostParticle2, &p, &v, 0.0f);
    }
    for (int i = 0; i < 7; i++) {
        inSphere(this, &p);
        p *= 2.999996f;
        p += spark1;
        inSphere(this, &v);
        v *= 5.0f;
        P_AddParticle(&shockoffrostParticle3, &p, &v, 0.0f);
        inSphere(this, &p);
        p *= 2.999996f;
        p += spark2;
        inSphere(this, &v);
        v *= 5.0f;
        P_AddParticle(&shockoffrostParticle3, &p, &v, 0.0f);
    }
    tilt -= 2000;
    int r = move(vel);
    if (r & 2) {
        if (hit)
            stop = 0;
    }
    if (r & 1)
        stop = 0;
    if (frameNm >= stop) {
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_ew_shockfrost_hit.anm"), this, 1.0f);
        addEffect(10, pos);
        for (int n = 0; n < (int)((int)eRand() * 0.0000152587890625f * 4.0f); n++) {
            PhProp *c = new (blockAlloc(sizeof(PhProp))) PhProp(pos, "fx.lmp", "iceshard.vif", "iceshard.tex", 1 << n, 0x112, 0, 1.0f);
            if (c) {
                c->speed.x = c->speed.x * 0.3f + vel.x * 0.3f * 1.716f;
                c->speed.y = c->speed.y * 0.3f + vel.y * 0.3f * 1.716f;
                c->speedZ *= 0.6f;
                c->initStuff(0x112);
            }
        }
        int shards = skill->evaluateRampAtRank(1, rank, &source);
        for (int i = 0; i < shards; i++) {
            short way = heading + (int)(eRand() % 32767) - 0x4000;
            for (int k = 0; k < 10; k++) {
                short a = eRand();
                Point3 to(pos.x + icos(a) * 24.0f, pos.y + isin(a) * 24.0f, pos.z);
                if (worldHitscan(world, pos, to - pos, 2.0f, 0) > 0.0f)
                    continue;
                way = a;
            }
            new (blockAlloc(sizeof(FrostShard))) FrostShard(pos, way, rank, (GameObject *)source.first->object, skill, last);
        }
        delete this;
    }
}
