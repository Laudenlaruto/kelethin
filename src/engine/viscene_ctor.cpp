// VIScene: the constructor. The classes are partial; the elements of the containers stand here only for their names.
#define VIMATRIX44_CTOR
#define VIPLANE_CTOR
#include "viscene.h"

VIScene::VIScene()
{
    stamp = 1;
    raster = 0;
    if (Clear() < 0)
        return;
}
