// Container instantiations of srs/tf17VIWalkFloorFilter.
#include "vicontainers.h"

class VICollBuffer;

template VIPool<VICollBuffer *>::VIPool();
template int VIPool<VICollBuffer *>::End() const;
template int VIPool<VICollBuffer *>::Size() const;

#include "vicontainers.h"

class VIClipEntry;
class VIPlane;
class VIVect3;

template VIPool<VICollBuffer *>::~VIPool();
template int VIPool<VICollBuffer *>::Clear();
#include "vimath.h"
#include "vielements.h"


template int VIArray<VIVect3>::Init(int);
template int VIArray<VIClipEntry>::Init(int);
template int VIArray<VIPlane>::Init(int);


template int VIArray<VIVect3>::DestroyPool();
template int VIArray<VIClipEntry>::DestroyPool();
template int VIArray<VIPlane>::DestroyPool();


template int VIPool<VICollBuffer *>::Begin() const;
template int VIPool<VICollBuffer *>::DestroyPool();
