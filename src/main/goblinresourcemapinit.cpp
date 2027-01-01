// The start-up code of the unit that begins with goblinResourceMap: its particles.
#include "gameobject.h"
#include "particle.h"

// What it loads.
GameObject::resourceMap goblinResourceMap[] = {
    {"goblin.lmp", 0},
    {"goblin.vif", 0},
    {"goblin.tex", 0},
    {"attack1.anm", 0},
    {"attack2.anm", 0},
    {"attack_xy.anm", 0},
    {"bowattak.anm", 0},
    {"bowidle.anm", 0},
    {"death.anm", 0},
    {"hit1.anm", 0},
    {"hit2.anm", 0},
    {"hit3.anm", 0},
    {"idlea.anm", 0},
    {"idleb.anm", 0},
    {"run.anm", 0},
    {"shmnidle.anm", 0},
    {"shmnspell.anm", 0},
    {"walk.anm", 0},
    {"block.anm", 0},
    {"blockhit.anm", 0},
    {"knokdown.anm", 0},
    {"knokinto.anm", 0},
    {"knokdwn_l1.anm", 0},
    {"knokdwn_l2.anm", 0},
    {"knokdwn_r1.anm", 0},
    {"knokdwn_r2.anm", 0},
    {0, 0},
};

ParticleDef iceballParticle1(100, 210, 238, 40, 4, 63, 105, 0, 50.0f, 100.0f, 0.0f, 1, 1, 4, 0);
