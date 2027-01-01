// Container instantiations of srs/Begin.
#include "vicontainers.h"

class VIHSpritePlay;

template int VIPool<VIHSpritePlay>::Begin() const;
template int VIPool<VIHSpritePlay>::End() const;
#include "vielements.h"


template int VIArray<VIHSpriteTrigger>::DestroyPool();
