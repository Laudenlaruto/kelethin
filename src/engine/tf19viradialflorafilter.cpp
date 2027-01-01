// Container instantiations of srs/tf19VIRadialFloraFilter.
#include "vicontainers.h"

class VIRadialFloraInst;

template VIArray<VIRadialFloraInst>::VIArray();
#include "vielements.h"


template VIArray<VIRadialFloraInst>::~VIArray();
template int VIArray<VIRadialFloraInst>::Init(int);


template int VIArray<VIRadialFloraModel>::DestroyPool();
template int VIArray<VIRadialFloraDist>::DestroyPool();
template int VIArray<VIRadialFloraSet>::DestroyPool();
