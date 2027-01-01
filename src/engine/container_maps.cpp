// Members of the trees in which retail has others expanded: these come first.
#include "vimap.h"
#include "vidictionary.h"

typedef VIDictionary::VIDictEntry VIDictEntry;

template int VIMap<unsigned int, int>::End() const;
template int VIMap<unsigned int, int>::Next(int) const;
template int VIMap<unsigned int, int>::DestroyPool();
template int VIMultiMap<float, int>::End() const;
template int VIMultiMap<float, int>::Next(int) const;
template int VIMultiMap<float, int>::DestroyPool();
template int VIMap<unsigned int, VIDictEntry>::DestroyPool();
template int VIMap<unsigned int, VIDictEntry>::Allocate();
