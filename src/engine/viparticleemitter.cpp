// Small accessors of srs/VIParticleEmitter.
#include "viparticlesystem.h"

float VIMotifBlender::Factor() const
{
    return factor;
}

VIParticleMotif *VIMotifBlender::Motif()
{
    return motif;
}

int VIParticleDefinition::Texture() const
{
    return texture;
}

void VIParticleDefinition::SetTextureConfiguration(int a0)
{
    textureConfiguration = a0;
}

const VIMatrix44 &VIParticleEmitter::Space() const
{
    return space;
}

const VIVect3 &VIParticleEmitter::Location() const
{
    return location;
}

const VIVect3 &VIParticleEmitter::LastLocation() const
{
    return lastLocation;
}

const VIMatrix33 &VIParticleEmitter::Direction() const
{
    return direction;
}

int VIParticleEmitter::ParticleCount() const
{
    return particleCount;
}

void VIParticleEmitter::ClearAttractor()
{
    hasAttractor = 0;
}

long VIParticleSystem::Time() const
{
    return time;
}

float VIParticleSystem::DeltaTime() const
{
    return delta;
}
