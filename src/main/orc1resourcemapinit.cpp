// The start-up code of the unit that begins with orc1ResourceMap: the lists of the commanders of the orcs.
#include "monsters.h"
#include "particle.h"

// What it loads.
GameObject::resourceMap orc1ResourceMap[] = {
    {"orc.lmp", 0},
    {"orc_low.vif", 0},
    {"orc_low.tex", 0},
    {"odeath1.anm", 0},
    {"odeath2.anm", 0},
    {"odeath3.anm", 0},
    {"odeath4.anm", 0},
    {"odeath5.anm", 0},
    {"odeath6.anm", 0},
    {"faceplant1.anm", 0},
    {"faceplant2.anm", 0},
    {"ohitreact1.anm", 0},
    {"ohitreact2.anm", 0},
    {"ohitreact3.anm", 0},
    {"ohitreact4.anm", 0},
    {"orun1.anm", 0},
    {"orun2.anm", 0},
    {"orun3.anm", 0},
    {"orun4.anm", 0},
    {"oattack1.anm", 0},
    {"oattack2.anm", 0},
    {"oattack3.anm", 0},
    {"oattack4.anm", 0},
    {"o6attack.anm", 0},
    {"oattackseq1.anm", 0},
    {"oattackseq2.anm", 0},
    {"oattackseq3.anm", 0},
    {"attack_xy.anm", 0},
    {"oblock.anm", 0},
    {"oroar.anm", 0},
    {"o1idlea.anm", 0},
    {"o1idleb.anm", 0},
    {"o2idlea.anm", 0},
    {"o2idleb.anm", 0},
    {"o3idlea.anm", 0},
    {"o3idleb.anm", 0},
    {"o5idlea.anm", 0},
    {"o5idleb.anm", 0},
    {"o4idlea.anm", 0},
    {"o4idleb.anm", 0},
    {"o6idlea.anm", 0},
    {"owalk1.anm", 0},
    {"owalk2.anm", 0},
    {"owalk3.anm", 0},
    {"owalk4.anm", 0},
    {"spel_poisonrain.anm", 0},
    {0, 0},
};

ListHead Orc::m_commanderList[20];
extern ParticleDef orcSlamParticle asm("slamParticle_007D7AF0");       // creature.h has the other slamParticle
ParticleDef orcSlamParticle(0, 15, 225, 255, 0, 5, 150, 0, -8.0f, 15.0f, -0.0f, 2, 2, 6, 0);
