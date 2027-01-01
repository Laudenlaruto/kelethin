// Container instantiations of srs/replace.
#include "vicontainers.h"

class VISpellEffect;

#include "vicontainers.h"

template VIPool<VISpellEffect *>::VIPool();
template VIPool<VISpellEffect *>::~VIPool();
template int VIPool<VISpellEffect *>::Clear();
template int VIPool<VISpellEffect *>::Allocate();
template int VIPool<VISpellEffect *>::DestroyPool();
template int VIPool<VISpellEffect *>::Next(int) const;
template int VIPool<VISpellEffect *>::Begin() const;
template int VIPool<VISpellEffect *>::End() const;
