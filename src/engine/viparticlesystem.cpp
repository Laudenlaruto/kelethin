// srs/VIParticleSystem.
#include "viparticlesystem.h"

void VIParticleEmitter::Purge()
{
    VILNode *node;
    while ((node = particles.RemHead()) != 0)
        system->unused.AddTail(node);
    particleCount = 0;
}
