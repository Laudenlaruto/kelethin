// VIParticleEmitter: the constructor.
#define VIMATRIX44_CTOR
#include "viparticlesystem.h"

VIParticleEmitter::VIParticleEmitter()
{
    system = 0;
    definition = 0;
    particleCount = 0;
    rest = 0.0f;
    direction.Identity();
    location = VIVect3(0.0f, 0.0f, 0.0f);
    lastLocation = VIVect3(0.0f, 0.0f, 0.0f);
    placed = 0;
    hasAttractor = 0;
    space.Identity();
}
