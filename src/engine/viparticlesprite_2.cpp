// Small accessors of srs/VIParticleSprite_2.
#include "viparticlesprite.h"

VIParticleDefinition *VIParticleSprite::ParticleDefinition()
{
    return emitter.definition;
}

VIParticleEmitter &VIParticleSprite::ParticleEmitter()
{
    return emitter;
}
