// The start-up code of the unit that begins with spiderResourceMap: its particles.
#include "gameobject.h"
#include "particle.h"

// What it loads.
GameObject::resourceMap spiderResourceMap[] = {
    {"spider.lmp", 0},
    {"spider.vif", 0},
    {"spider.tex", 0},
    {"icespider.vif", 0},
    {"icespider.tex", 0},
    {"onyxspider.vif", 0},
    {"onyxspider.tex", 0},
    {"idle_1.anm", 0},
    {"walk.anm", 0},
    {"attack1.anm", 0},
    {"hit.anm", 0},
    {"death.anm", 0},
    {"run.anm", 0},
    {"idle_2.anm", 0},
    {"grun1.vag", 0},
    {"sattack1.vag", 0},
    {"sattack2.vag", 0},
    {"sdeath1.vag", 0},
    {"sdeath2.vag", 0},
    {"shit1.vag", 0},
    {"shit2.vag", 0},
    {"shit3.vag", 0},
    {0, 0},
};

extern ParticleDef ectopileParticle1 asm("ectopileParticle1_007D7210");
ParticleDef ectopileParticle1(50, 50, 20, 150, 40, 40, 10, 0, 32.928444f, 46.332661f, -1.20938f, 2, 0, 4, 0);
ParticleDef particlePoisonDrop(10, 65, 10, 53, 10, 65, 10, 0, 20.5f, 1.0f, -8.65f, 0, 0, 6, 0);
