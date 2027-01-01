// VIPool<T>::DestroyPool instances from units where the iterators were inlined into it.
#define VIPOOL_INLINE_ITERATORS
#include "vicontainers.h"

class VIMaterialPal;
class VIParticleMotif;
class VISprite;

template int VIPool<VIMaterialPal *>::DestroyPool();
template int VIPool<VIParticleMotif *>::DestroyPool();
template int VIPool<VISprite *>::DestroyPool();
