// ColdArrowProjectile::terminate (main/ColdArrowProjectile), on its own like coldarrowcollision.cpp.
#include "skillobjects.h"
#include "gameobject.h"
#include "creature.h"
#include "insphere.h"
#include "light.h"
#include "list.h"
#include "particle.h"
#include "vec.h"

float icos(int a);
float isin(int a);
void objectAddToDeleteList(GameObject *o);
extern ParticleDef pack, coldSpeck, coldSmoke;

// The arrow is gone. If it hit something (1 = a creature, which is packed in ice) ice flies back the way it came.
void ColdArrowProjectile::terminate(int hit)
{
    if (done)
        return;
    if (hit) {
        Point3 at, v;
        if (hit == 1) {
            Point3 front;
            front.x = pos.x + icos(heading) * radius;
            front.y = pos.y + isin(heading) * radius;
            front.z = pos.z;
            for (int i = 0; i < level * 10 + 27; i++) {
                v = randomPoint(this);
                if (v.x * vel.x + v.y * vel.y > 0.707f) {
                    v.x = -v.x;
                    v.y = -v.y;
                }
                at = front + v * (level / 3 + 2);
                v *= 0.0f;
                P_AddParticle(&pack, &at, &v, 0.0f);
            }
        }
        for (int i = 0; i < level * 20 * 0.5f; i++) {
            v = randomPoint(this) * 31.0f;
            if (v.x * vel.x + v.y * vel.y > 0.707f) {
                v.x = -v.x;
                v.y = -v.y;
            }
            at = pos + randomPoint(this) * radius * 2.0f;
            P_AddParticle(&coldSpeck, &pos, &v, 0.0f);
            if (!(i & 3)) {
                v *= 0.75f;
                P_AddParticle(&coldSmoke, &pos, &v, 0.0f);
            }
        }
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_we_coldarrow_hit.anm"), this, 1.0f);
    }
    objectAddToDeleteList(this);
    done = 1;
}
