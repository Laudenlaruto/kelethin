// SpellWizardBeam::~SpellWizardBeam (unit main/SkillWizardBeam), on its own.
#include "spells.h"
#include "list.h"
#include "vec.h"

void P_DeleteTrail(int trail);
void blockFree(void *p);

class Creature;
class Skill;

#include "creature.h"


// Deletes the beam's trails: the three of the beam, the bolts', the glow and a pair per extra beam.
SpellWizardBeam::~SpellWizardBeam()
{
    P_DeleteTrail(trailA);
    P_DeleteTrail(trailB);
    P_DeleteTrail(trailC);
    for (int i = 0; i < 5; i++)
        P_DeleteTrail(bolt[i].trail);
    P_DeleteTrail(trailF);
    for (int j = 0; j < nm; j++) {
        P_DeleteTrail(trailD[j]);
        P_DeleteTrail(trailE[j]);
    }
}
