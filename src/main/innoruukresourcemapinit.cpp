// The start-up code of the unit that begins with innoruukResourceMap: its particles.
#include "gameobject.h"
#include "particle.h"

// What it loads.
GameObject::resourceMap innoruukResourceMap[] = {
    {"innoruuk.lmp", 0},
    {"innoruuk.vif", 0},
    {"innoruuk.tex", 0},
    {"cast1.anm", 0},
    {"death.anm", 0},
    {"drophamr.anm", 0},
    {"evileye1.anm", 0},
    {"evileye2.anm", 0},
    {"evileye3.anm", 0},
    {"ham180.anm", 0},
    {"hamtak1.anm", 0},
    {"hamtak2.anm", 0},
    {"hateaura.anm", 0},
    {"hitreact1.anm", 0},
    {"idle2.anm", 0},
    {"idle1.anm", 0},
    {"lightning.anm", 0},
    {"stomp.anm", 0},
    {"talk.anm", 0},
    {"walk1.anm", 0},
    {"walk2.anm", 0},
    {"hammer.vif", 0},
    {"hammer.tex", 0},
    {"spel_innoruuk_lightning.anm", 0},
    {"spel_innoruuk_shock.anm", 0},
    {"spel_innoruuk_shock_hit.anm", 0},
    {"spel_innoruuk_stomp.anm", 0},
    {"spel_innoruuk_summon.anm", 0},
    {0, 0},
};

ParticleDef innoruukParticle1(0, 255, 0, 255, 0, 255, 0, 255, 80.0f, 30.0f, 0.0f, 2, 3, 0, 0);
ParticleDef innoruukParticle2(255, 0, 0, 255, 255, 0, 0, 255, 80.0f, 30.0f, 0.0f, 2, 3, 6, 0);
ParticleDef innoruukParticle3(255, 0, 0, 255, 255, 0, 0, 255, 80.0f, 30.0f, 0.0f, 1, 3, 6, 0);
ParticleDef summonhammerParticle(220, 15, 0, 90, 33, 30, 28, 0, 10.0f, 20.0f, 0.0f, 1, 1, 4, 0);
ParticleDef shockwaveInnoruukParticle(142, 108, 51, 110, 108, 5, 0, 0, 20.0f, 8.0f, 0.0f, 1, 1, 2, 0);
ParticleDef shockwaveInnoruukParticle2(255, 255, 255, 255, 255, 255, 255, 0, 5.0f, 5.0f, 0.0f, 1, 1, 2, 0);
ParticleDef hateballParticle(220, 15, 0, 90, 115, 10, 10, 0, 3.0f, 3.0f, 0.0f, 0, 1, 4, 0);
ParticleDef hateballSmokeParticle(0, 0, 0, 80, 33, 30, 28, 0, 8.0f, 75.0f, 0.0f, 2, 0, 6, 0);
ParticleDef disintoInnoruukParticle(261, 290, 64, 257, 267, 20, 25, 0, 9.6f, 8.6f, 0.0f, 3, 1, 8, 0);
