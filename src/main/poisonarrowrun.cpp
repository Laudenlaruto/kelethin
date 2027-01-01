// PoisonArrowProjectile::msg_run (unit main/SkillPoisonArrow).
#include "skillobjects.h"
#include "gameobject.h"
#include "light.h"
#include "vec.h"
#include "insphere.h"

struct ParticleDef;
extern ParticleDef poisonSmoke;
extern ParticleDef poisonFleck;
void P_AddParticle(ParticleDef *def, Point3 *at, Point3 *vel, float t);

// Flies until it hits something or times out, trailing poison smoke and flecks.
void PoisonArrowProjectile::msg_run()
{
    if (!done) {
        age++;
        int hit = move(vel) & 1;
        if (hit) {
            terminate(hit);
            return;
        }
        if (age >= 0x259) {
            terminate(0);
            return;
        }
        *(Point3 *)&light.x = pos;
        lightUpdatePosition(&light);
        for (int i = 0; i < 0x2E; i++) {
            Point3 vel;
            Point3 at;
            vel = randomPoint(this) * 30.0f;
            at = pos + randomPoint(this) * radius * 0.507995f;
            if (i & 1)
                P_AddParticle(&poisonSmoke, &at, &vel, 0.0f);
            else
                P_AddParticle(&poisonFleck, &at, &vel, 0.0f);
        }
    }
}
