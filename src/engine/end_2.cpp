// Container instantiations of srs/End_2.
#include "vicontainers.h"

class VIHSpriteAttachment;
class VIHSpritePlayNode;

template int VIPool<VIHSpritePlayNode>::End() const;
template int VIPool<VIHSpritePlayNode>::Begin() const;
template int VIPool<VIHSpriteAttachment>::Size() const;
#include "vielements.h"


template VIArray<VIHSpriteTrigger>::~VIArray();
template VIPool<VIHSpriteAttachment>::~VIPool();
template VIPool<VIHSpritePlay>::~VIPool();
template VIPool<VIHSpritePlayNode>::~VIPool();
