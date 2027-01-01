// The start-up code of the unit that begins with soulResourceMap: its particles.
#include "gameobject.h"
#include "particle.h"

// What it loads.
GameObject::resourceMap soulResourceMap[] = {
    {"soul.lmp", 0},
    {"soul1.vif", 0},
    {"soul1.tex", 0},
    {"soul2.vif", 0},
    {"soul2.tex", 0},
    {"hitreact.anm", 0},
    {"idle1.anm", 0},
    {"idle2.anm", 0},
    {"idle3.anm", 0},
    {"run.anm", 0},
    {"catch_so.anm", 0},
    {"club_so.anm", 0},
    {"flight_so.anm", 0},
    {"idle_so.anm", 0},
    {"shoot_so.anm", 0},
    {"walk_so.anm", 0},
    {"pelys_so.anm", 0},
    {"killed.anm", 0},
    {"free.anm", 0},
    {0, 0},
};

ParticleDef soulParticle(25, 36, 87, 125, 22, 24, 143, 24, 34.17f, 0.714f, 5.0f, 3, 1, 8, 0);
