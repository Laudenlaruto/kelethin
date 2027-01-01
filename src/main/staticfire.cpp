// Unit main/StaticFire.
#include "gameobject.h"
#include "lightset.h"
#include "vec.h"
#include "creature.h"

// The same with its life and size given; with four or more objects close by it burns half as long.
StaticFire::StaticFire(Point3 at, float life, int n, float scale)
    : GameObject(at, 0, 0), light(at + Point3(0.0f, 0.0f, 36.0f), 255, 128, 0, 0, 120.0f, 1.0f)
{
    f6F = 0;
    f70 = 0;
    init();
    f7C = n;
    f50 = life;
    f68 *= scale;
    f6E = 1;
    GameObject *found[0x80];
    Point3 lo(pos.x - 30.0f, pos.y - 30.0f, pos.z - 30.0f);
    Point3 hi(pos.x + 30.0f, pos.y + 30.0f, pos.z + 30.0f);
    objectFindInBox(lo, hi, found, 0x80);
    int count = 0;
    for (int i = 0; found[i]; i++) {
        if (found[i] != this) {
            if (typeid(*found[i]) == typeid(StaticFire))
                lightDeactivate(&((StaticFire *)found[i])->light);
            count++;
        }
    }
    if (count >= 4)
        f7C /= 2;
}

// Ages and moves every live smokelet in the ring buffer (f78..f7A), retiring the ones that outlived the fire's lifetime.
void StaticFire::updateSmokelets()
{
    int i = f7A;
    if (i != f78) {
        short lim = (short)(int)f58;
        Smokelet *e = smokelets;
        do {
            Smokelet *p = &e[i];
            i++;
            p->age += 7;
            p->x += p->dx;
            p->y += p->dy;
            if ((short)p->age >= lim) {
                if (++f7A == f76)
                    f7A = 0;
            }
            i = (i == f76) ? 0 : i;
        } while (i != f78);
    }
}

void memFree(void *p);

StaticFire::~StaticFire()
{
    if (f6F)
        memFree(smokelets);
}

void objectAddToRunList(GameObject *o);
void objectAlwaysDraw(GameObject *o);

void StaticFire::init()
{
    radius = 16.0f;
    heading = 0;
    c28 = 60;
    f78 = 0;
    f7A = 0;
    unsigned r = eRand() % 300;
    f68 = 25000.0f;
    flags |= 0x40001;
    f7C = -1;
    f64 = 1.0f;
    f54 = 1.0f;
    f6C = 0;
    f4C = (float)(int)r;
    newWind(heading);
    objectAddToRunList(this);
    objectAlwaysDraw(this);
    if (f6F) {
        f76 = 250;
        smokelets = (Smokelet *)memAlloc(0x9C4, "smokebomb");
        f50 = 600.0f;
    } else {
        f50 = 480.0f;
        f76 = 100;
        smokelets = (Smokelet *)text;
        if (f70)
            f50 = 240.0f;
    }
}

// Turns the wind to a new heading: a unit vector scaled to 3.73, added to the drift of every fourth smokelet from a random start.
void StaticFire::newWind(int angle)
{
    Point3 n;
    float c = icos(angle);
    float s = isin(angle);
    int i = f7A;
    n.z = 0.0f;
    float inv = 1.0f / sqrtf(c * c + s * s);
    c *= inv;
    s *= inv;
    f74 = (short)(int)(s * 3.7333332f);
    f72 = (short)(int)(c * 3.7333332f);
    n.x = c;
    n.y = s;
    int r = eRand() & 3;
    if (i != f78) {
        Smokelet *e = smokelets;
        do {
            Smokelet *p = &e[i];
            if ((i & 3) == r) {
                p->dx += f72;
                p->dy += f74;
            }
            i++;
            i = (i == f76) ? 0 : i;
        } while (i != f78);
    }
}

// Adds a smokelet at a random point inside the fire's sphere (folded above the ground), with a random sideways drift.
void StaticFire::addSmokelet()
{
    Point3 d;
    Point3 w;
    Point3 v;
    do {
        v.x = (float)(int)eRand() * 0.0000152587890625f * 2.0f - 1.0f;
        v.y = (float)(int)eRand() * 0.0000152587890625f * 2.0f - 1.0f;
        v.z = (float)(int)eRand() * 0.0000152587890625f * 2.0f - 1.0f;
    } while (v.x * v.x + v.y * v.y + v.z * v.z > 1.0f);
    Point3 *pw = &w;
    *pw = v;
    float s = radius * f64;
    d.x = pw->x * s;
    d.y = pw->y * s;
    d.z = pw->z * s;
    if (d.z < 0.0f)
        d.z = -d.z;
    int n = f78 + 1;
    if (n == f76)
        n = 0;
    if (n != f7A) {
        Smokelet *p = &(smokelets)[f78];
        p->x = (short)(int)(d.x * 16.0f);
        p->y = (short)(int)(d.y * 16.0f);
        p->age = (short)(int)(d.z * 16.0f);
        p->dx = (short)(int)(((float)(int)eRand() * 0.0000152587890625f - 0.5f) * 0.016666666f * 224.0f);
        p->dy = (short)(int)(((float)(int)eRand() * 0.0000152587890625f - 0.5f) * 0.016666666f * 224.0f);
        f78 = n;
    }
}


// A fire placed in the world: an orange light just above it, and the tags choose its size and behaviour.
StaticFire::StaticFire(Point3 at, short h, char **tags) : GameObject(at, 0, tags), light(pos + Point3(0.0f, 0.0f, 36.0f), 255, 128, 0, -16, 120.0f, 0.0f)
{
    if (findTagString("bigOne", 0))
        f6F = findTagInt("bigOne", 0);
    else
        f6F = 0;
    if (findTagString("smallOne", 0))
        f70 = findTagInt("smallOne", 0);
    else
        f70 = 0;
    init();
    if (findTagString("lockWind", 0))
        f6C = findTagInt("lockWind", 0);
    if (findTagString("radius", 0))
        radius = (float)findTagInt("radius", 0);
    if (findTagString("density", 0))
        f54 = (float)findTagInt("density", 0);
    if (findTagString("fire", 0))
        f6E = findTagInt("fire", 0);
    else
        f6E = 1;
}


// The particles of the unit.
#include "particle.h"
extern ParticleDef fireParticle asm("fireParticle_008D63C0");
ParticleDef fireParticle(300, 200, 48, 88, 244, 56, 4, 26, 26.0f, 11.0f, 2.3f, 1, 1, 0, 0);
ParticleDef fireParticleCut(136, 131, 92, 136, 391, 46, 67, 0, 25.0f, 5.0f, 0.5f, 1, 1, 9, 0);
extern ParticleDef sparkParticle asm("sparkParticle_008D6460");
ParticleDef sparkParticle(375, 267, 92, 128, 55, 55, 4, 0, 5.0f, 8.0f, -0.37f, 2, 2, 0, 0);
