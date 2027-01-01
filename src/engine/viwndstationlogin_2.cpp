// Container instantiations of srs/VIWndStationLogin_2.
#include "vicontainers.h"

class VIWorldLeaf;
class VIWorldNode;
class VIWorldRegion;
class VIZone;

template VIArray<VIZone>::VIArray();
template VIArray<VIWorldRegion>::VIArray();
template VIArray<int>::VIArray();
template VIArray<VIWorldNode>::VIArray();
template VIArray<VIWorldLeaf>::VIArray();

#include "vicontainers.h"

template VIArray<int>::~VIArray();
#include "vielements.h"


template int VIArray<VIZone>::Init(int);
template int VIArray<VIWorldRegion>::Init(int);
template VIArray<VIZone>::~VIArray();
template VIArray<VIWorldRegion>::~VIArray();
template VIArray<VIWorldNode>::~VIArray();
template VIArray<VIWorldLeaf>::~VIArray();
template int VIArray<VIWorldNode>::Init(int);
template int VIArray<VIWorldLeaf>::Init(int);


template int VIArray<VIWorldRegion>::DestroyPool();
template int VIArray<VIWorldNode>::DestroyPool();
template int VIArray<VIWorldLeaf>::DestroyPool();
