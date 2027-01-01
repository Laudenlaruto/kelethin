// The emitters of VIParticleSystem, by priority: VIMultiMap<float, VIEmitterEntry>.
#define VIMATRIX44_COPY         // an entry is copied into the map
#include "viscenequery.h"

template int VIMultiMap<float, VIEmitterEntry>::Insert(const float &, const VIEmitterEntry &);
template int VIMultiMap<float, VIEmitterEntry>::EraseFixup(int);
template int VIMultiMap<float, VIEmitterEntry>::Size() const;
template int VIMultiMap<float, VIEmitterEntry>::Erase(int);
template int VIMultiMap<float, VIEmitterEntry>::AddNode(int, int);
template int VIMultiMap<float, VIEmitterEntry>::LeftRotate(int);
template int VIMultiMap<float, VIEmitterEntry>::RightRotate(int);
template int VIMultiMap<float, VIEmitterEntry>::Allocate();
template int VIMultiMap<float, VIEmitterEntry>::LinkFreeChain(int);
template int VIMultiMap<float, VIEmitterEntry>::FreeNode(int);
template int VIMultiMap<float, VIEmitterEntry>::Begin() const;
template int VIMultiMap<float, VIEmitterEntry>::Next(int) const;
template int VIMultiMap<float, VIEmitterEntry>::DestroyPool();
