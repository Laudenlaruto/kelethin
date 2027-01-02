// ExplodeArrowProjectile::msg_collision (main/ExplodeArrowProjectile), on its own like explodearrowctor.cpp.
#include "skillobjects.h"
#include "gameobject.h"
#include "vec.h"
#include "creature.h"
#include "insphere.h"
#include "balance.h"

static inline float random01(GameObject *o) { return (int)o->eRand() * 0.0000152587890625f; }

void P_AddParticle(ParticleDef *def, Point3 *pos, Point3 *vel, float life);
extern ParticleDef trail_008D7090;

// Flies one step along its velocity, ends on
// a hit or after 600 frames, otherwise sprays 6 sparks from a random point inside the unit sphere scaled by 3, offset
// by a random fraction of the arrow's velocity.
void ExplodeArrowProjectile::msg_run()
{
    if (done)
        return;
    age++;
    int hit = move(vel) & 1;
    if (hit) {
        terminate(1);
        return;
    }
    if (age >= 0x259) {
        terminate(0);
        return;
    }
    for (int i = 0; i < 6; i++) {
        Point3 vel;
        Point3 at;
        vel = randomPoint(this) * 3.0f;
        at = pos + this->vel * 0.016666666f * ((float)(int)eRand() * 0.0000152587890625f);
        P_AddParticle(&trail_008D7090, &at, &vel, 0.0f);
    }
}

// A hit on an enemy of the archer damages every enemy in a box around the arrow (its size is the skill's value 2), then ends the arrow; from level 6 and 12 on the blast carries an extra attack flag.
void ExplodeArrowProjectile::msg_collision(GameObject *other)
{
    if (!owner.first || !(((Creature *)owner.first->object)->flags & 0x20) || !((Creature *)owner.first->object)->isEnemy(other))
        return;
    int attack = 0;
    int range = skill->evaluateRampAtRank(2, level, ((Creature *)owner.first->object));
    if (level >= 6)
        attack = level < 12 ? 0x40000 : 0x80000;
    float r = range;
    Point3 lo(pos.x - r, pos.y - r, pos.z - r);
    Point3 hi(pos.x + r, pos.y + r, pos.z + r);
    GameObject *found[512];
    objectFindInBox(lo, hi, found, 512);
    for (int i = 0; found[i]; i++) {
        GameObject *o = found[i];
        if (((Creature *)owner.first->object)->isEnemy(o)) {
            float damage = spellDamage(skill->evaluateRampAtRank(0, level, ((Creature *)owner.first->object)), owner.first->object);
            int most = (int)(damage + damage * 0.2f * random01(this));
            gameAttackResolver(o, ((Creature *)owner.first->object), damage, most, 100000, 0, 0, attack, 0, false);
        }
    }
    terminate(2);
}

extern "C" int sprintf(char *, const char *, ...);
void makeExplosion(Point3 at, float size);
void gameSetCameraShake(float amount, bool quiet);

// The larger of two, by the EE's own instruction like minF in spellharmtouchrun.cpp: retail has max.s f12,f20,f12 with the constant first, and
// every maximum in C++ (>?, ?:, if) puts it second and schedules the product differently.
static inline float maxF(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a > b ? a : b;
#else
    asm("max.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}

// Complete and identical to retail with maxF. Ends the arrow once; a hit sounds off on ice or stone, blows up with a flash and shakes the
// camera.
void ExplodeArrowProjectile::terminate(int hit)
{
    if (!done) {
        if (hit) {
            char name[0x40];
            if (levelFlags & 0x40000) {
                sprintf(name, "impct_mtl_ice%d.anm", (eRand() & 3) + 1);
                addEffect(8, pos);
            } else {
                sprintf(name, "impct_mtl_stone%d.anm", (eRand() & 3) + 1);
                addEffect(2, pos);
            }
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", name), this, 1.0f);
            soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_we_explarrow_hit.anm"), this, 1.0f);
            makeExplosion(pos, maxF(1.0f, level * 0.1f));
            new (blockAlloc(sizeof(LightEffect))) LightEffect(pos, 255.0f, 10.0f, 10.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 120.0f, 60.0f, 0.5f, 0.25f);
            gameSetCameraShake((float)(level / 2), false);
        }
        objectAddToDeleteList(this);
        done = 1;
    }
}
// The particles of the unit.
#include "particle.h"
extern ParticleDef trail asm("trail_008D7090");
ParticleDef trail(193, 112, 39, 61, 54, 51, 33, 14, 16.0f, 0.3f, -0.4f, 1, 2, 2, 0);
