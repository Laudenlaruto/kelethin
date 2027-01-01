// Container instantiations of srs/tf16VIRealmInterface.
#include "../ptrint.h"
#include "vimap.h"

class VIColorBuffer;
class VIXMLCallbackData;
class VIEEBucket;
class VIMaterial;
class VIMaterialPal;
class VIPrimBuffer;
class VIRFont;
class VIRadialFloraDist;
class VIRadialFloraModel;
class VIRadialFloraSet;
class VIRasterMaterialLRU;
class VISurface;
class VIZoneRoom;
class VIZoneStaticTableElem;

#include "vimap.h"

class VIResourceElem;

#include "vielements.h"

template VIList<void (*)(VIXMLCallbackData)>::VIList();
template VIPool<VIPrimBuffer *>::VIPool();
template VIList<VIPrimBuffer *>::VIList();
template VIPool<VIColorBuffer *>::VIPool();
template VIPool<VISurface *>::VIPool();
template VIList<VISurface *>::VIList();
template VIList<VIMaterial>::VIList();
template VIPool<VIMaterialPal *>::VIPool();
template VIPool<VIRasterMaterialLRU>::VIPool();
template VIPool<VIRFont *>::VIPool();
template VIPool<VIEEBucket>::VIPool();
template VIArray<VIZoneRoom>::VIArray();
template VIArray<VIZoneStaticTableElem>::VIArray();
template VIArray<VIRadialFloraModel>::VIArray();
template VIArray<VIRadialFloraDist>::VIArray();
template VIArray<VIRadialFloraSet>::VIArray();
template VIPool<VIPrimBuffer *>::~VIPool();
template VIPool<VIColorBuffer *>::~VIPool();
template VIPool<VISurface *>::~VIPool();
template VIPool<VIMaterialPal *>::~VIPool();
template VIPool<VIRFont *>::~VIPool();
template VIList<VIPrimBuffer *>::~VIList();
template VIList<VISurface *>::~VIList();
template VIList<VIMaterial>::~VIList();
template VIPool<VIRasterMaterialLRU>::~VIPool();
template VIPool<VIEEBucket>::~VIPool();
template VIArray<VIZoneStaticTableElem>::~VIArray();
template VIArray<VIRadialFloraModel>::~VIArray();
template VIArray<VIRadialFloraDist>::~VIArray();
template VIArray<VIRadialFloraSet>::~VIArray();
template int VIPool<VIPrimBuffer *>::Init(int);
template int VIPool<VISurface *>::Init(int);
template int VIPool<VIMaterialPal *>::Init(int);
template int VIPool<VIRasterMaterialLRU>::Init(int);
template int VIPool<VIColorBuffer *>::Clear();
template int VIPool<VIPrimBuffer *>::Clear();
template int VIPool<VISurface *>::Clear();
template int VIPool<VIMaterialPal *>::Clear();
template int VIPool<VIRFont *>::Clear();
template int VIPool<VIRasterMaterialLRU>::Clear();
template int VIPool<VIPrimBuffer *>::Allocate();
template int VIPool<VIColorBuffer *>::Allocate();
template int VIPool<VIRFont *>::Allocate();
template int VIPool<VISurface *>::Allocate();
template int VIArray<VIZoneStaticTableElem>::DestroyPool();
template int VIPool<VIPrimBuffer *>::DestroyPool();
template int VIPool<VIColorBuffer *>::DestroyPool();
template int VIPool<VISurface *>::DestroyPool();
template int VIPool<VIRasterMaterialLRU>::DestroyPool();
template int VIPool<VIRFont *>::DestroyPool();
template ptrint VIList<VIPrimBuffer *>::Next(ptrint) const;
template ptrint VIList<VISurface *>::Next(ptrint) const;
template int VIPool<VIColorBuffer *>::Begin() const;
template int VIPool<VIPrimBuffer *>::Begin() const;
template int VIPool<VISurface *>::Begin() const;
template int VIPool<VIMaterialPal *>::Begin() const;
template int VIPool<VIRFont *>::Begin() const;
template int VIPool<VIRasterMaterialLRU>::Begin() const;
template int VIPool<VIEEBucket>::Begin() const;
template ptrint VIList<void (*)(VIXMLCallbackData)>::End() const;
template int VIPool<VIColorBuffer *>::End() const;
template int VIPool<VIPrimBuffer *>::End() const;
template ptrint VIList<VIPrimBuffer *>::End() const;
template int VIPool<VISurface *>::End() const;
template ptrint VIList<VISurface *>::End() const;
template int VIPool<VIMaterialPal *>::End() const;
template int VIPool<VIRFont *>::End() const;
template ptrint VIList<VIMaterial>::End() const;
template int VIPool<VIRasterMaterialLRU>::End() const;
template int VIPool<VIEEBucket>::End() const;
template int VIMultiMap<unsigned int, int>::End() const;
template int VIList<void (*)(VIXMLCallbackData)>::Size() const;
template int VIPool<VISurface *>::Size() const;
template int VIList<VIMaterial>::Size() const;
template int VIPool<VIPrimBuffer *>::Size() const;
template int VIPool<VIColorBuffer *>::Size() const;
template int VIPool<VIMaterialPal *>::Size() const;
template int VIPool<VIRFont *>::Size() const;
template int VIPool<VIRasterMaterialLRU>::Size() const;
