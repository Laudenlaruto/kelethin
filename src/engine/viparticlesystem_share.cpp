// VIParticleSystem::ShareParticleDefinition.
#include "viparticlesystem.h"

int VIParticleSystem::ShareParticleDefinition(int i)
{
    VIResource &resource = *definitions[i];
    resource.users++;
    return 0;
}
