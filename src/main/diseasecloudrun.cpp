// DiseaseCloud::msg_run (unit main/DiseaseCloud).
#include "gameobject.h"
#include "attribute.h"

// The three particle definitions live elsewhere.
struct ParticleDef;
extern ParticleDef diseasecorpseParticle1;
extern ParticleDef diseasecorpseParticle2;
extern ParticleDef diseasecorpseParticle3;
void P_AddParticle(ParticleDef *def, Point3 *at, Point3 *vel, float t);
extern int frameNm;
void objectFindInBox(Point3 lo, Point3 hi, GameObject **out, int max);

#include "diseasecloud.h"
static inline void randomUnit(GameObject *o, Point3 &v)
{
    do {
        v.x = 2.0f * ((float)(int)o->eRand() * 0.0000152587890625f) - 1.0f;
        v.y = 2.0f * ((float)(int)o->eRand() * 0.0000152587890625f) - 1.0f;
        v.z = 2.0f * ((float)(int)o->eRand() * 0.0000152587890625f) - 1.0f;
    } while (v.x * v.x + v.y * v.y + v.z * v.z > 1.0f);
}

static inline void scale3(Point3 &v, float s)
{
    v.x *= s;
    v.y *= s;
    v.z *= s;
}

static inline void add3(Point3 &v, const Point3 &o)
{
    v.x += o.x;
    v.y += o.y;
    v.z += o.z;
}

// Each frame the cloud grows and gives off three kinds of puffs; every 30 frames it infects those in
// reach other than its owner (players spare players).
void DiseaseCloud::msg_run()
{
    if (frameNm < endFrame) {
        Point3 vel;
        Point3 at;
        if (cloudRadius < (float)size)
            cloudRadius += 0.5f;
        for (int i = 0; i < size / 10; i++) {
            randomUnit(this, at);
            scale3(at, cloudRadius);
            add3(at, pos);
            randomUnit(this, vel);
            scale3(vel, 6.0f);
            P_AddParticle(&diseasecorpseParticle1, &at, &vel, 0.0f);
        }
        for (int j = 0; j < size / 10; j++) {
            randomUnit(this, at);
            scale3(at, cloudRadius);
            add3(at, pos);
            randomUnit(this, vel);
            scale3(vel, 6.0f);
            P_AddParticle(&diseasecorpseParticle2, &at, &vel, 0.0f);
        }
        for (int k = 0; k < size / 10; k++) {
            randomUnit(this, at);
            scale3(at, cloudRadius);
            add3(at, pos);
            randomUnit(this, vel);
            scale3(vel, 12.0f);
            P_AddParticle(&diseasecorpseParticle3, &at, &vel, 0.0f);
        }
        if (frameNm % 30 == 0) {
            GameObject *list[64];
            float r = (int)cloudRadius;
            Point3 lo, hi;
            Point3 *plo = &lo, *phi = &hi;
            float x = pos.x, y = pos.y, z = pos.z;
            float lx = x - r;
            float ly = y - r;
            float lz = z - r;
            float hx = x + r;
            float hy = y + r;
            float hz = z + r;
            plo->x = lx;
            plo->y = ly;
            plo->z = lz;
            phi->x = hx;
            phi->y = hy;
            phi->z = hz;
            objectFindInBox(lo, hi, list, 64);
            for (int i = 0; list[i]; i++) {
                GameObject *e = list[i];
                if (this->owner.first) {
                    GameObject *owner = (GameObject *)this->owner.first->object;
                    if (owner != e && !((owner->flags & 0x40) && (e->flags & 0x40))) {
                        item::description desc;
                        setAttribute(&desc, 0x26, strength, strength, 0);
                        gameAttackResolver(e, 0, 0.0f, 0.0f, 100000, 0, 0, 0x1000040, &desc, false);
                    }
                }
            }
        }
    } else {
        delete this;
    }
}
