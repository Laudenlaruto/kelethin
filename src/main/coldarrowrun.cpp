// ColdArrowProjectile::msg_run (unit main/ColdArrowProjectile).
#include "skillobjects.h"
#include "gameobject.h"
#include "light.h"
#include "vec.h"
#include "insphere.h"

struct ParticleDef;
extern ParticleDef coldSmoke;
extern ParticleDef coldSpeck;
void P_AddParticle(ParticleDef *def, Point3 *at, Point3 *vel, float t);

// Flies until it hits something or times out, trailing smoke and ice specks.
void ColdArrowProjectile::msg_run()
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
        Point3 vel;
        Point3 at;
        for (int i = 0; i < 7; i++) {
            vel = randomPoint(this) * 15.0f;
            at = pos + randomPoint(this) * radius * 0.25f;
            P_AddParticle(&coldSmoke, &at, &vel, 0.0f);
        }
        for (int j = 0; j < 1; j++) {
            vel = randomPoint(this) * 14.0f;
            at = pos + randomPoint(this) * radius * 0.25f;
            P_AddParticle(&coldSpeck, &at, &vel, 0.0f);
        }
    }
}
