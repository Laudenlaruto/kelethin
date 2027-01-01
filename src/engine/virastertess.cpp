// srs/VIRasterTess.

#include "virastertess.h"

int VIRasterTess::Init()
{
    top = -1;
    resultCount = 0;
    InitTree();
    return 0;
}
