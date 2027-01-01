// srs/VIParticleEmitter: emitter location.
#include "viparticlesystem.h"

void VIParticleEmitter::SetLocation(const VIVect3 &v)
{
    lastLocation = location;
    location = v;
    if (!placed) {
        placed = 1;
        lastLocation = location;
    }
}
