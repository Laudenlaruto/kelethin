// The start-up code of the unit that begins with antResourceMap: its particles.
#include "gameobject.h"
#include "particle.h"

// What it loads.
GameObject::resourceMap antResourceMap[] = {
    {"ant.lmp", 0},
    {"ant.vif", 0},
    {"ant.tex", 0},
    {"ant_black.tex", 0},
    {"attack1.anm", 0},
    {"attack2.anm", 0},
    {"death1.anm", 0},
    {"death2.anm", 0},
    {"death3.anm", 0},
    {"hit_reaction.anm", 0},
    {"idle_a.anm", 0},
    {"idle_b.anm", 0},
    {"idle_c.anm", 0},
    {"walk.anm", 0},
    {"spit.anm", 0},
    {"projectile.vif", 0},
    {"projectile.tex", 0},
    {"projectile.anm", 0},
    {"spel_ant_spit.anm", 0},
    {"spel_ant_spit_hit.anm", 0},
    {0, 0},
};

extern ParticleDef ectopileParticle1 asm("ectopileParticle1_007D7170");
ParticleDef ectopileParticle1(50, 50, 20, 150, 40, 40, 10, 0, 32.928444f, 46.332661f, -1.20938f, 2, 0, 4, 0);
ParticleDef AntWaveParticle1(2, 83, 74, 224, 31, 43, 31, 214, 82.17f, 74.714f, 0.0f, 1, 3, 2, 0);
