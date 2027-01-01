// srs/VIRasterTess.

#include "virastertess.h"

struct VITessVertex;

int VIRasterTess::Tessellate(int count, VITessVertex *vertices)
{
    top = -1;
    resultCount = 0;
    Tessellate(0, count, vertices);
    return 0;
}
