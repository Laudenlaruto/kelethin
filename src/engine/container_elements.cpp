// Members of VIPool, VIVector and VIArray that depend on the size of what is in them.
#define VIPOOL_CALL_DESTROYPOOL
#include "viloader.h"
#include "vieesurfcache.h"

template int VIPool<VILoaderTrans>::Allocate();
template int VIPool<VIEEBucket>::Allocate();
template int VIPool<VIEEBucket>::Erase(int);
template int VIVector<VISceneDisplayElem>::Allocate();
template int VIVector<VISceneDisplayElem>::Clear();
template int VIVector<VISceneDisplayElem>::Init(int);
template int VIArray<VIResourceElem>::Clear();
template int VIPool<VIEEBucket>::End() const;
template int VIPool<VIEEBucket>::Insert(const VIEEBucket &, int);
template int VIPool<VIRasterMaterialLRU>::MoveToLast(int);
template int VIPool<VIRasterMaterialLRU>::DestroyPool();
template int VIPool<VIRasterMaterialLRU>::Allocate();
