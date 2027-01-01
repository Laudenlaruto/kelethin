// The start-up code of the unit that begins with playerStartPos: its particles.
#include "particle.h"

Point3 playerStartPos[4];

extern ParticleDef trailParticleSpark asm("trailParticleSpark_007D0B20");
ParticleDef trailParticleSpark(200, 200, 150, 300, 200, 175, 100, 0, 2.0f, 5.0f, -20.0f, 1, 2, 2, 0);
