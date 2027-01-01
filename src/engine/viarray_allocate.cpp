// VIArray<T>::Allocate instances.
#include "vicontainers.h"
#include "vielements.h"

template VIArray<VIZoneRoom>::~VIArray();
template int VIArray<char>::Clear();
template int VIArray<int>::Clear();
template int VIArray<char>::Allocate();
template int VIArray<int>::Allocate();
template int VIArray<VIVect3>::Allocate();
template int VIArray<VIPlane>::Allocate();
template int VIArray<VIZoneNode>::Allocate();
template int VIArray<VIWorldNode>::Allocate();
template int VIArray<VIHSpriteTrigger>::Allocate();
template int VIArray<VIWorldRegion>::Allocate();
template int VIArray<VIRadialFloraModel>::Allocate();
template int VIArray<VIZone>::Allocate();
template int VIArray<VIZoneLeaf>::Allocate();
template int VIArray<VIWorldLeaf>::Allocate();
template int VIArray<VIResourceElem>::Allocate();
template int VIArray<VIRadialFloraSet>::Allocate();
template int VIArray<VIRadialFloraDist>::Allocate();
template int VIArray<VIZoneStaticTableElem>::Allocate();
template int VIArray<VIClipEntry>::Allocate();
template int VIArray<VIZoneRoom>::Allocate();
template int VIArray<VICSpritePartEmitter>::Allocate();
template int VIArray<VIZoneRoom>::DestroyPool();
template int VIArray<VIRadialFloraInst>::DestroyPool();
template int VIArray<VIZone>::DestroyPool();
template int VIArray<VICSpritePartEmitter>::DestroyPool();
