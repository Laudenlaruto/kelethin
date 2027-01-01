// SpellDiseaseEffect's constructor (unit main/SpellDiseaseEffect), on its own for the same reasons as spelldiseaseshieldctor.cpp.
#include "player.h"
#include "list.h"
#include "vec.h"
#include "insphere.h"

extern int frameNm;
extern unsigned int syncRandState;

SpellDiseaseEffect::SpellDiseaseEffect(int seconds, int r, Creature *c, GameObject *target, Skill *skill) : Spell(r, c, 0)
{
    if (target)
        listOnewayLink(&owner, LINKS(target), target);
    this->seconds = seconds;
    endFrame = frameNm + seconds * 0x3C;
    victim = c;
    for (int i = 0; i < 16; i++) {
        inSphere(this, &dirs[i]);
        Point3 *d = &dirs[i];
        float scale = caster->radius;
        d->x *= scale;
        d->y *= scale;
        d->z *= scale;
        inSphere(this, &vels[i]);
    }
    power = r;
    diseaseSkill = skill;
}
