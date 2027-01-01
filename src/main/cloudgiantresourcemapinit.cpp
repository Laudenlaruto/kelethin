// The start-up code of the unit that begins with cloudgiantResourceMap: its particles.
#include "gameobject.h"
#include "particle.h"

// What it loads.
GameObject::resourceMap cloudgiantResourceMap[] = {
    {"cloud_g.lmp", 0},
    {"g1.vif", 0},
    {"g1.tex", 0},
    {"180atak.anm", 0},
    {"atakwind1.anm", 0},
    {"atakwind2.anm", 0},
    {"boltconjure.anm", 0},
    {"bolthrow.anm", 0},
    {"boltsalm.anm", 0},
    {"boltwalk.anm", 0},
    {"death_a.anm", 0},
    {"death_b.anm", 0},
    {"hamtak1.anm", 0},
    {"hamtak2.anm", 0},
    {"hitleft.anm", 0},
    {"hitright.anm", 0},
    {"idle1.anm", 0},
    {"idle2.anm", 0},
    {"kick.anm", 0},
    {"quake.anm", 0},
    {"throw.anm", 0},
    {"walk.anm", 0},
    {"bolt.vif", 0},
    {"bolt.tex", 0},
    {"hammer.vif", 0},
    {"hammer.tex", 0},
    {"rock.vif", 0},
    {"rock.tex", 0},
    {"spel_cloudg_bolt_conjure.anm", 0},
    {"spel_cloudg_bolt_hit.anm", 0},
    {"spel_cloudg_bolt_slam.anm", 0},
    {"spel_cloudg_throw.anm", 0},
    {"spel_cloudg_wind.anm", 0},
    {0, 0},
};

ParticleDef breathParticle1(100, 210, 238, 90, 4, 63, 105, 0, 11.0f, 50.0f, 0.0f, 1, 1, 4, 0);
