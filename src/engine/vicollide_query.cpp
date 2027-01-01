// VICollide: Query, by the kind of buffer.

#include "vicollide.h"

class VIBBox;
class VIQueryTriList;

int VICollide::Query(const VIBBox &a, const VIBBox &b, VIQueryTriList &list, VICollBuffer &buffer)
{
    switch (buffer.type) {
    case 0:
        return QueryBufferV(a, b, list, buffer);
    case 1:
        return QueryBufferPackV(a, b, list, buffer);
    case 3:
        return QueryBufferPackVGF(a, b, list, buffer);
    default:
        return -1;
    }
}
