// The start-up code of the unit that begins with particlesPaused: the particle systems and what draws them.
#define PARTICLE_CTORS
#include "particle.h"
#include "resource.h"

char particlesPaused = 0;

ParticleLists globalSystem;         // the one used outside any opened system
ParticleLists globalSystemSave;
ResourceMap particletex("engine.lmp", "particletex.tex");
ResourceMap trailTexture("engine.lmp", "trail.tex");
ResourceMap blanktex("engine.lmp", "blank.tex");

SingleParticle singleBuffer[1024];

ParticleLine lineBuffer[128];

ParticleDef invisible(0, 0, 0, 0, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 2, 0, 0, 0);
ParticleSystem PS[16];

Bolt bolt[20];
