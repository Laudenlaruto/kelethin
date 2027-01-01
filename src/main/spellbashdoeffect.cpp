// SpellBash::doEffect (unit main/SkillBash), on its own: SpellBash is declared here from what the function reads.
#include "spells.h"
#include "player.h"
#include "insphere.h"

extern ParticleDef effectParticle_008D7270;
Player *netGetLocalObject(Creature *c);


// A copy of a, scaled.
static inline Point3 times(const Point3 &a, float s) { return Point3(a.x * s, a.y * s, a.z * s); }

void SpellBash::doEffect()
{
    Player *p = netGetLocalObject((Creature *)caster);
    int n = modelGetNmShadowPoints(p->modelHeader);
    for (int i = 0; i < 0xCB; i++) {
        float size;
        Point3 spot, vel;
        modelGetShadowPos(p->modelHeader, &p->animation, p->pos, p->heading, (int)eRand() % n, &spot, &size, 0, 1.0f);
        vel = times(randomPoint(this), 13.0f);
        P_AddParticle(&effectParticle_008D7270, &spot, &vel, 0.0f);
    }
}
