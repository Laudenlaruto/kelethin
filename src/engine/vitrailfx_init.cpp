// srs/VITrailFx: Init, and the pool of trails.
#include "../ptrint.h"
#include "vicolor.h"
#include "vilist.h"
#include "vimath.h"
#include "viraster_class.h"
#include "vitrailfx.h"

#ifndef FAYDARK_PC
void *operator new[](__SIZE_TYPE__ size) throw();
#endif

class VIRaster;
class VIDictionary;

extern VITrailFx *sTrailFxPool;
extern ptrint sMaterialHandle_0118E7D8;

int VITrailFx::Init(long now, int count, float newLife)
{
    Clear();
    time = now;
    life = newLife;
    pool = new SEGMENT[count];
    for (int i = 0; i < count; i++)
        unused.AddTail(&pool[i]);
    return 0;
}

int VITrailFxClear(VIRaster &raster, VIDictionary &dictionary)
{
    if (sTrailFxPool)
        delete[] sTrailFxPool;
    if (sMaterialHandle_0118E7D8 != -1) {
        raster.ReleaseMaterial(sMaterialHandle_0118E7D8, dictionary);
        sMaterialHandle_0118E7D8 = -1;
    }
    return 0;
}
