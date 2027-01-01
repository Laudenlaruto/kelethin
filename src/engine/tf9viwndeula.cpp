// Container instantiations of srs/tf9VIWndEula.
#include "vicontainers.h"

class VIParticleDefinition;

#include "vicontainers.h"

template VIPool<VIParticleDefinition *>::VIPool();
template VIPool<VIParticleDefinition *>::~VIPool();
template int VIPool<VIParticleDefinition *>::Clear();
template int VIPool<VIParticleDefinition *>::Next(int) const;
template int VIPool<VIParticleDefinition *>::Begin() const;
template int VIPool<VIParticleDefinition *>::End() const;
