// RainOfFireSpell::msg_run (main/RainOfFire), on its own.
#include "gameobject.h"
#include "creature.h"
#include "attribute.h"
#include "insphere.h"
#include "light.h"
#include "list.h"
#include "particle.h"
#include "vec.h"

void soundStopSound(int id);
extern ParticleDef rainoffireCloud, rainoffireDrops;

#include "rainoffirespell.h"
inline float randf(GameObject *o) { return (float)(int)o->eRand() * 0.0000152587890625f; }

inline void lightSetRadius(Light *l, float radius)
{
    l->radius = radius;
    l->worldRadius = radius;
    float falloff = 1.0f / (radius * radius);
    l->intensity = falloff;
    l->worldDirZ = falloff;
}

// The smaller of two, by the EE's own instruction like in spellharmtouchrun.cpp.
static inline float minF(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a < b ? a : b;
#else
    asm("min.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}

// The cloud moves on. While it is there fire falls from it, and once a second it hurts the enemies of its caster within its radius. In the end
// it shrinks away.
void RainOfFireSpell::msg_run()
{
    int i;
    if (frameNm > startFrame) {
        pos += this->vel;
        Point3 p = pos;
        cloudRadius *= growth;
        *(Point3 *)&light.x = p;
        lightUpdatePosition(&light);
        lightSetRadius(&light, light.radius * growth);
        if (growth == 1.0f) {
            for (i = 0; i < 5; i++) {
                Point3 at, v;
                int a = eRand();
                float far = randf(this) * minF(65.0f, cloudRadius * 1.179976f);
                v = randomPoint(this) * 10.0f;
                at.x = pos.x + icos(a) * far;
                at.y = pos.y + isin(a) * far;
                at.z = pos.z + 113.0f;
                P_AddParticle(&rainoffireCloud, &at, &v, 0.0f);
            }
            for (i = 0; i < 5; i++) {
                short a = eRand();
                float far = randf(this);
                Point3 at(icos(a) * (far * cloudRadius), isin(a) * (far * cloudRadius), 0.0f);
                at.z = 89.0f - randf(this) * 20.0f;
                Point3 v(0.0f, 0.0f, 0.0f);
                at.x += p.x;
                at.y += p.y;
                at.z += p.z;
                P_AddParticle(&rainoffireDrops, &at, &v, 0.0f);
            }
        }
        if (frameNm % 60 == 0) {
            GameObject *found[64];
            Point3 lo(pos.x - cloudRadius, pos.y - cloudRadius, pos.z - cloudRadius);
            Point3 hi(pos.x + cloudRadius, pos.y + cloudRadius, pos.z + cloudRadius);
            objectFindInBox(lo, hi, found, 64);
            Creature *caster = 0;
            if (this->owner.first)
                caster = (Creature *)this->owner.first->object;
            for (i = 0; found[i]; i++) {
                if (caster->isEnemy(found[i])) {
                    item::description d;
                    setAttribute(&d, 0x15, this->damage, this->damage, 0);
                    gameAttackResolver(found[i], this->owner.first ? (GameObject *)this->owner.first->object : 0, this->damage, this->damage, 100000, 0, 0, 0xC000, &d, false);
                }
            }
        }
        if (frameNm > endFrame) {
            soundStopSound(sound);
            sound = -1;
            growth = 0.95f;
            if (cloudRadius < 12.0f)
                delete this;
        }
    }
}
