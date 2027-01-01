// Units in which retail inlined the iterators into their callers.
#define VIMAP_INLINE_ITERATORS
#include "vimap.h"

template int VIMap<unsigned int, int>::DestroyPool();
template int VIMultiMap<float, int>::Prev(int) const;
