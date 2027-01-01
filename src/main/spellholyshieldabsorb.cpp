// SpellHolyShield::manaAbsorbOnHit (unit main/SkillHolyShield), on its own.
#include "skillbase.h"
#include "spells.h"
#include "gameobject.h"
#include "insphere.h"
#include "vec.h"

void P_OpenParticleSystem(int id);
void P_CloseParticleSystem(int id);
extern ParticleDef hshit;
void *blockAlloc(int size);

// Particles fly off the caster's model, a light flashes when the last flash is long enough ago, and the share of the damage that costs mana
// instead is returned.
float SpellHolyShield::manaAbsorbOnHit()
{
    int points = modelGetNmShadowPoints(caster->getModel());
    _modelHeader *model = caster->getModel();
    P_OpenParticleSystem(particles);
    for (int i = 0; i < 241; i++) {
        Point3 at, v;
        float spin;
        modelGetShadowPos(model, &caster->animation, caster->pos, caster->heading, (int)eRand() % points, &at, &spin, 0, 1.0f);
        v = randomPoint(this) * 37.0f;
        P_AddParticle(&hshit, &at, &v, 0.0f);
    }
    P_CloseParticleSystem(particles);
    if (flashWait <= 0.0f) {
        new (blockAlloc(sizeof(LightEffect))) LightEffect(caster->pos + Point3(0.0f, 0.0f, 60.0f), 64.0f, 64.0f, 125.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 120.0f, 60.0f, 0.5f,
                                           0.263002f);
        flashWait = 0.263002f;
    }
    return skill->evaluateRampAtRank(0, rank) * 0.01f;
}
