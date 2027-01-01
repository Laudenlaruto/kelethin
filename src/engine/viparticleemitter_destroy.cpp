// VIParticleEmitter and VIParticleSystem: emptying them.
#define VIBBOX_CORNERS
#include "vicontainers.h"
#include "vilist.h"
#include "viparticlesystem.h"

void VIParticleEmitter::Destroy()
{
    if (system) {
        Remove();
        VILNode *particle;
        while ((particle = particles.RemHead()) != 0)
            system->unused.AddTail(particle);
        system = 0;
        definition = 0;
        particleCount = 0;
        space.Identity();
    }
    UnlinkAllMotifBlenders();
}

VIBBox VIParticleEmitter::DynamicBounds() const
{
    return VIBBox(dynamicBounds.min, dynamicBounds.max);
}

void VIParticleSystem::Purge()
{
    for (VIParticleEmitter *emitter = (VIParticleEmitter *)emitters.head; emitter->next; emitter = (VIParticleEmitter *)emitter->next) {
        VILNode *particle;
        while ((particle = emitter->particles.RemHead()) != 0)
            emitter->system->unused.AddTail(particle);
        emitter->particleCount = 0;
    }
}

int VIParticleSystem::ReleaseAllParticleDefinitions(VIDictionary &dictionary)
{
    int i;
    while ((i = definitions.Begin()) != definitions.End())
        ReleaseParticleDefinition(i, dictionary);
    definitions.Clear();
    return 0;
}
