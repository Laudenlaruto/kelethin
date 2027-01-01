// The start-up code of the unit that begins with lavaMonsterResourceMap: its particles.
#include "gameobject.h"
#include "particle.h"

// What it loads.
GameObject::resourceMap lavaMonsterResourceMap[] = {
    {"lavabst.lmp", 0},
    {"lavabeast.vif", 0},
    {"lavabeast.tex", 0},
    {"lb_block.vif", 0},
    {"lb_block.tex", 0},
    {"death2.anm", 0},
    {"death1.anm", 0},
    {"hit1.anm", 0},
    {"hit2.anm", 0},
    {"hit3.anm", 0},
    {"idle1.anm", 0},
    {"lava_launch.anm", 0},
    {"pivot.anm", 0},
    {"rise.anm", 0},
    {"roar.anm", 0},
    {"run.anm", 0},
    {"slam.anm", 0},
    {"slap_left.anm", 0},
    {"slap_right.anm", 0},
    {"swipe_combo.anm", 0},
    {"swipe_left.anm", 0},
    {"swipe_right.anm", 0},
    {"taunt.anm", 0},
    {"throw.anm", 0},
    {"throw2.anm", 0},
    {"underground.anm", 0},
    {"walk.anm", 0},
    {"block.anm", 0},
    {"lavarock.vif", 0},
    {"lavarock.tex", 0},
    {"spel_lavabst_throw.anm", 0},
    {"spel_lavabst_throw_hit.anm", 0},
    {0, 0},
};

ParticleDef lavamonsterParticle1(295, 195, 111, 413, 226, 11, 14, -11, 4.0f, 6.0f, -6.0f, 3, 1, 0, 0);
ParticleDef lavamonsterParticle2(255, 0, 0, 255, 255, 0, 0, 255, 80.0f, 80.0f, 0.0f, 1, 3, 6, 0);
ParticleDef lavaSparkParticle(302, 195, 291, 385, 206, 58, 27, 0, 2.4f, 28.15f, -14.5f, 1, 2, 0, 0);
