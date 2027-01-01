// VIParticleSprite: Create.
#include "viparticlesprite.h"
#include "viscene.h"

class VIParticleDefinition;

int VIParticleSprite::Create(int newDefinition, VIScene &scene)
{
    VIParticleSystem *system = &scene.particles;
    if (!system)
        return -1;
    if (emitter.Create(system, system->ParticleDefinition(newDefinition)) < 0)
        return -1;
    bounds = emitter.StaticBounds();
    sphere.Init(bounds);
    definition = newDefinition;
    system->ShareParticleDefinition(newDefinition);
    return 0;
}
