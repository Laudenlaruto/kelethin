// The start-up code of the unit that begins with udkResourceMap: its particles.
#include "gameobject.h"
#include "particle.h"

// What it loads.
GameObject::resourceMap udkResourceMap[] = {
    {"udk.lmp", 0},
    {"udk.vif", 0},
    {"udk.tex", 0},
    {"attak1.anm", 0},
    {"attak2.anm", 0},
    {"attak3.anm", 0},
    {"attak4.anm", 0},
    {"block.anm", 0},
    {"conjure.anm", 0},
    {"hitreaction.anm", 0},
    {"idlea.anm", 0},
    {"idleb.anm", 0},
    {"taunt.anm", 0},
    {"walk.anm", 0},
    {"walkatak.anm", 0},
    {"death.anm", 0},
    {"hh_atak1.anm", 0},
    {"hh_atak2.anm", 0},
    {"hh_atak3.anm", 0},
    {"hh_rearup.anm", 0},
    {"hh_run.anm", 0},
    {"hh_trot.anm", 0},
    {"sword.vif", 0},
    {"sword.tex", 0},
    {"shield.vif", 0},
    {"shield.tex", 0},
    {0, 0},
};

ParticleDef udkParticle2(51, 46, 25, 50, 99, 31, 16, 167, 5.0f, 5.0f, 0.0f, 2, 0, 9, 0);
ParticleDef udkParticle3(51, 46, 25, 50, 99, 31, 16, 167, 10.0f, 6.0f, 0.0f, 0, 1, 9, 0);
ParticleDef udkParticle4(51, 46, 25, 50, 99, 31, 16, 50, 5.0f, 5.0f, 0.0f, 3, 0, 9, 0);
