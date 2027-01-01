// DiseaseTrail's constructor (unit main/SkillDiseaseTrail), on its own: skill.h clashes with creature.h (both define Spell).
#include "skillobjects.h"
#include "gameobject.h"

void objectAddToRunList(GameObject *o);

#include "skill.h"

// A trail of disease left by the spell: lives for the skill's second rank value in seconds' worth of frames.
DiseaseTrail::DiseaseTrail(int r, Point3 p, Point3 dir, GameObject *owner, Skill *s) : GameObject(p, 0, 0)
{
    flags |= 0x4421F;
    if (owner)
        listOnewayLink(&source, LINKS(owner), owner);
    skill = s;
    rank = r;
    pos = p;
    radius = 33.0f;
    height = 36.0f;
    objectUpdateInGrid(this);
    end = dir;
    endFrame = frameNm + skill->evaluateRampAtRank(1, rank) * 60;
    objectAddToRunList(this);
}
