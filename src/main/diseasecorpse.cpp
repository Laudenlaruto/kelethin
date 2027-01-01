// Unit main/DiseaseCorpse.
#include "gameobject.h"
#include "creature.h"

void *blockAlloc(int size);

#include "diseasecloud.h"
class DiseaseCorpse : public GameObject {
public:
    ListHead f4C;               // 0x4C
    int f50;                    // 0x50: the cloud's amount
    int f54;                    // 0x54: the reach it looks for victims in
    DiseaseCorpse(Point3 at, int amount, GameObject *owner);
    void msg_run();
};

// Looks for objects with flags 0x28 (alive and a body) in its reach; each one gets a disease cloud, up to half of f50 of them;
// then it removes itself.
void DiseaseCorpse::msg_run()
{
    GameObject *list[64];
    int count = 0;
    float r = f54;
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
    for (int i = 0; list[i] && count < f50 / 2; i++) {
        GameObject *e = list[i];
        if ((e->flags & 0x28) == 0x28 && f4C.first) {
            count++;
            void *p = blockAlloc(sizeof(DiseaseCloud));
            if (p) {
                Point3 v = e->pos;
                new (p) DiseaseCloud(v, f50, (GameObject *)f4C.first->object);
            }
        }
    }
    delete this;
}

void objectAddToRunList(GameObject *o);

// What a creature leaves when it dies of disease: it lives (flags 0x480B) with the cloud's amount and is linked to its owner.
DiseaseCorpse::DiseaseCorpse(Point3 at, int amount, GameObject *owner) : GameObject(at, 0, 0)
{
    ListHead *list = (ListHead *)&f4C;
    list->first = 0;
    if (owner)
        listOnewayLink(list, LINKS(owner), owner);
    f50 = amount;
    f54 = 120;
    flags |= 0x480B;
    objectAddToRunList(this);
}

// The particles of the unit.
#include "particle.h"
ParticleDef diseasecorpseParticle1(98, 121, 66, 50, 63, 85, 30, 0, 15.0f, 20.0f, -2.0f, 2, 0, 2, 0);
ParticleDef diseasecorpseParticle2(125, 179, 15, 50, 65, 116, 0, 0, 15.0f, 20.0f, -2.0f, 2, 0, 2, 0);
ParticleDef diseasecorpseParticle3(0, 0, 0, 54, 25, 25, 25, 0, 10.0f, 10.0f, 0.0f, 2, 0, 9, 0);
