// The start-up code of the unit that begins with vampireResourceMap: its particles.
#include "gameobject.h"
#include "particle.h"

// What it loads.
GameObject::resourceMap vampireResourceMap[] = {
    {"vampire.lmp", 0},
    {"nasvara.vif", 0},
    {"nasvara.tex", 0},
    {"attak1.anm", 0},
    {"attak2.anm", 0},
    {"attak3.anm", 0},
    {"crawl.anm", 0},
    {"death1.anm", 0},
    {"death2.anm", 0},
    {"death3.anm", 0},
    {"evad3l.anm", 0},
    {"evad3r.anm", 0},
    {"evade.anm", 0},
    {"hitreact.anm", 0},
    {"hitreact2.anm", 0},
    {"idle1.anm", 0},
    {"idle2.anm", 0},
    {"idle3.anm", 0},
    {"idle4.anm", 0},
    {"jump.anm", 0},
    {"tocrawl.anm", 0},
    {0, 0},
};

extern ParticleDef smokeParticle asm("smokeParticle_007D7F20");
ParticleDef smokeParticle(1, 1, 1, 200, 1, 1, 1, 20, 15.5f, 100.2f, 5.65f, 2, 0, 6, 0);
