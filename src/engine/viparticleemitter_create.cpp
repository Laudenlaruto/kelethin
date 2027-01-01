// VIParticleEmitter: starting one, and the space it can reach.
#define VIBBOX_COPY
#include "viparticlesystem.h"

class VIParticleDefinition;

int VIParticleEmitter::Create(VIParticleSystem *newSystem, VIParticleDefinition *newDefinition)
{
    Destroy();
    system = newSystem;
    definition = newDefinition;
    version = 0;
    particleCount = 0;
    rest = 0;
    direction.Identity();
    space.Identity();
    location = VIVect3(0.0f, 0.0f, 0.0f);
    lastLocation = VIVect3(0.0f, 0.0f, 0.0f);
    placed = 0;
    hasAttractor = 0;
    system->emitters.AddTail(this);
    attributes = *(VIParticleAttributes *)definition;
    RecomputeStaticBBox();
    dynamicBounds.min.Set(0.0f, 0.0f, 0.0f);
    dynamicBounds.max.Set(0.0f, 0.0f, 0.0f);
    return 0;
}

VIBBox VIParticleEmitter::StaticBounds() const
{
    VIBBox result;
    VIVect3 corners[8];
    staticBounds.Store(corners);
    for (int i = 0; i < 8; i++) {
        corners[i] = corners[i] * direction;
        corners[i] += location;
        result.Bound(i == 0, corners[i]);
    }
    return result;
}
