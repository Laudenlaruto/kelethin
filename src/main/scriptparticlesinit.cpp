// The start-up code of the unit that begins with scriptParticles: its particles.
#include "particle.h"

extern ParticleDef scriptParticle0, scriptParticle1, scriptParticle2;
ParticleDef *scriptParticles[3] = {&scriptParticle0, &scriptParticle1, &scriptParticle2};

ParticleDef scriptParticle0(0, 0, 0, 0, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 2, 0);
ParticleDef scriptParticle1(0, 0, 0, 0, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 2, 0);
ParticleDef scriptParticle2(0, 0, 0, 0, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 2, 0);
