// SpellDiseaseTrail's constructor (unit main/SkillDiseaseTrail), on its own: retail has Spell's and DiseaseTrail's
// constructors inlined in it, and an inline definition would drop the out-of-line copy from diseasetrailctor.cpp.
#include "skillobjects.h"
#include "spells.h"

int soundPlaySequence(AnimationHeader *h, Point3 at, float volume);

inline DiseaseTrail::DiseaseTrail(int r, Point3 p, Point3 dir, GameObject *owner, Skill *s) : GameObject(p, 0, 0)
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

SpellDiseaseTrail::SpellDiseaseTrail(Point3 a, int r, Creature *c, Skill *s) : Spell(r, c, s)
{
    caster = c;
    rank = r;
    skill = s;
    at = a;
    end = (int)(frameNm + 180.0f);
    DiseaseTrail *t = new (blockAlloc(sizeof(DiseaseTrail))) DiseaseTrail(rank, at, at, caster, skill);
    if (t) {
        listOnewayLink(&trail, LINKS(t), t);
        soundPlaySequence((AnimationHeader *)lumpFindResource("fx.lmp", "spel_de_distrail.anm"), caster->pos, 1.0f);
    }
}
