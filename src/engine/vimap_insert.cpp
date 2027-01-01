// Insertion into and removal from the red-black trees of VIMap, VIMultiMap and VISet.
#include "vielements.h"
#include "vimap.h"

typedef VIDictionary::VIDictEntry VIDictEntry;

template int VIMap<int, int>::Insert(const int &, const int &);
template int VIMap<int, int>::EraseFixup(int);
template int VIMap<unsigned int, int>::Insert(const unsigned int &, const int &);
template int VIMap<unsigned int, int>::EraseFixup(int);
template int VIMap<unsigned int, VIDictEntry>::Insert(const unsigned int &, const VIDictEntry &);
template int VIMap<unsigned int, VIDictEntry>::EraseFixup(int);
template int VIMap<int, VIEESurfCacheInfo>::Insert(const int &, const VIEESurfCacheInfo &);
template int VIMap<int, VIEESurfCacheInfo>::EraseFixup(int);
template int VIMultiMap<float, int>::Insert(const float &, const int &);
template int VIMultiMap<float, int>::EraseFixup(int);
template int VIMultiMap<unsigned int, int>::Insert(const unsigned int &, const int &);
template int VIMultiMap<unsigned int, int>::EraseFixup(int);
template int VISet<VIWnd *>::Insert(VIWnd *const &);
template int VISet<VIWnd *>::EraseFixup(int);

template int VIMultiMap<float, int>::Last() const;
template int VIMultiMap<unsigned int, int>::LowerBound(const unsigned int &) const;
template const unsigned int &VIMultiMap<unsigned int, int>::Key(int) const;
template const int &VIMap<int, VIEESurfCacheInfo>::Key(int) const;
template int VIMultiMap<float, int>::Size() const;
template int VIMap<unsigned int, VIDictEntry>::Size() const;
