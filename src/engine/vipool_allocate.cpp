// VIPool<T>::Allocate for the instances where retail calls DestroyPool() instead of inlining it.
#define VIPOOL_CALL_DESTROYPOOL
#include "vicontainers.h"

class VIMaterialPal;
class VICollBuffer;
class VIParticleDefinition;
class VIParticleMotif;
class VISprite;

template int VIPool<VIMaterialPal *>::Allocate();
template int VIPool<VICollBuffer *>::Allocate();
template int VIPool<VIParticleDefinition *>::Allocate();
template int VIPool<VIParticleMotif *>::Allocate();
template int VIPool<VISprite *>::Allocate();
