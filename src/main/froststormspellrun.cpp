// FrostStormSpell::msg_run (main/FrostStorm), on its own.
#include "gameobject.h"
#include "creature.h"
#include "attribute.h"
#include "insphere.h"
#include "light.h"
#include "list.h"
#include "particle.h"
#include "vec.h"

void *blockAlloc(int size);
void objectUpdateInGrid(GameObject *o);
void objectAddToRunList(GameObject *o);
float worldFindPointHeight(_worldHeader *w, Point3 at);
extern ParticleDef froststormParticle1, froststormParticle2, froststormParticle4;

inline double fabs(double x) { return __builtin_fabs(x); }

inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

inline void lightSetRadius(Light *l, float radius)
{
    l->radius = radius;
    l->worldRadius = radius;
    float falloff = 1.0f / (radius * radius);
    l->intensity = falloff;
    l->worldDirZ = falloff;
}

// (msg_draw and msg_run, which do not have it inline, are in gutchunk.cpp)
inline FrostStormIceShard::FrostStormIceShard(Point3 at, Point3 v, float s) : GameObject(at, 0, 0)
{
    flags |= 0x421D;
    pos = at;
    landed = 0;
    expireFrame = frameNm + 120;
    vel = v;
    scale = s;
    radius = s * 12.0f;
    objectUpdateInGrid(this);
    objectAddToRunList(this);
}

inline float area(float width, float length) { return width * length; }

// The same in square feet (a unit is an inch).
inline float squareFeet(float width, float length) { return width * 0.006944444f * length; }

// The storm moves on. While it blows, snow and ice fall from 120 units above it and mist lies on the ground below; twice a second it hurts
// the enemies of its caster within its radius (everybody, without a caster). In the end it shrinks away.
void FrostStormSpell::msg_run()
{
    int i;
    if (frameNm > f50) {
        pos += f60;
        Point3 p = pos;
        f54 *= f58;
        *(Point3 *)&light.x = p;
        lightUpdatePosition(&light);
        lightSetRadius(&light, light.radius * f58);
        if (f58 == 1.0f) {
            Point3 at, v;
            for (i = 0; i < area(f54 * 0.008333333f, f54 * 0.2f); i++) {
                inSphere(this, &at);
                at *= f54 * 1.000006f;
                at.z = randf(this) * 12.0f + 120.0f;
                at += pos;
                inSphere(this, &v);
                v *= 7.0f;
                v.z *= 11.036939f;
                v.z = -fabs(v.z);
                P_AddParticle(&froststormParticle1, &at, &v, 0.0f);
            }
            for (i = 0; i < area(f54 * 0.008333333f, f54 * 0.2f); i++) {
                inSphere(this, &at);
                at *= f54 * 0.999999f;
                at.z = randf(this) * 12.0f + 120.0f;
                at += pos;
                inSphere(this, &v);
                v *= 6.8f;
                v.z *= 2.073994f;
                v.z = -fabs(v.z);
                P_AddParticle(&froststormParticle2, &at, &v, 0.0f);
            }
            if (frameNm % 10 == 0) {
                for (i = 0; i < squareFeet(f54 * 0.051f, f54); i++) {
                    inSphere(this, &at);
                    at *= f54 * 1.000001f;
                    at.z = randf(this) * 12.0f + 120.0f;
                    at += pos;
                    inSphere(this, &v);
                    v.x *= 0.205004f;
                    v.y *= 0.205004f;
                    v.z *= 3.999987f;
                    v.z = -fabs(v.z);
                    new (blockAlloc(sizeof(FrostStormIceShard))) FrostStormIceShard(at, v, 1.0f);
                }
            }
            for (i = 0; i < area(f54 * 0.008333333f, f54 * 0.399999f); i++) {
                short a = eRand();
                float far = randf(this);
                Point3 at(icos(a) * (far * f54), isin(a) * (far * f54), 0.0f);
                Point3 v(0.0f, 0.0f, 0.0f);
                at.x += pos.x;
                at.y += pos.y;
                at.z += pos.z;
                at.z = worldFindPointHeight(world, at) + 5.0f;
                if (at.z >= pos.z - 148.0f)
                    P_AddParticle(&froststormParticle4, &at, &v, 0.0f);
            }
        }
        if (frameNm % 30 == 0) {
            GameObject *found[64];
            Point3 lo(pos.x - f54, pos.y - f54, pos.z - f54);
            Point3 hi(pos.x + f54, pos.y + f54, pos.z + f54);
            objectFindInBox(lo, hi, found, 64);
            for (i = 0; found[i]; i++) {
                if (!f6C.first || ((Creature *)f6C.first->object)->isEnemy(found[i])) {
                    item::description d;
                    int half = (int)(f5C * 0.5f);
                    setAttribute(&d, 0x16, half, half, 0);
                    gameAttackResolver(found[i], f6C.first ? (GameObject *)f6C.first->object : 0, f5C * 0.5f, f5C * 0.5f, 100000, 0, 0, 0, &d,
                                       false);
                }
            }
        }
        if (frameNm > f4C) {
            f58 = 0.95f;
            if (f54 < 12.0f)
                delete this;
        }
    }
}
