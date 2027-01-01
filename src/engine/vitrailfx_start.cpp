// srs/VITrailFx: the material and the pool of the trails.
#include "../ptrint.h"
#include "vilist.h"
#include "vimaterial.h"
#include "viraster_class.h"
#include "viraster_types.h"
#include "vitrailfx.h"

class VIDictionary;

#ifndef FAYDARK_PC
void *operator new[](__SIZE_TYPE__ size) throw();
#endif

extern ptrint sMaterialHandle_0118E7D8;     // PC64: 8 bytes, port/data/tables.inc has and fills 4
extern VITrailFx *sTrailFxPool;
static VILList sFreeTrailFx;
static VILList sActiveTrailFx;
static VILList sInactiveTrailFx;

int VITrailFxInit(VIRaster &raster, VIDictionary &dictionary)
{
    sMaterialHandle_0118E7D8 = raster.CreateMaterial(0);
    if (sMaterialHandle_0118E7D8 == -1)
        return -1;
    VIMaterial &material = *raster.Material(sMaterialHandle_0118E7D8);
    material.Init(1);
    material.SetLayerFillType(0, VIMATERIALFILL_SOLID);
    material.SetLayerModulate(0, 1);
    material.SetDither(0);
    material.SetLayerBlendMode(0, VIALPHABLEND_1);
    material.SetZWrite(0);
    material.SetZTest(1);
    sFreeTrailFx.Init();
    sActiveTrailFx.Init();
    sInactiveTrailFx.Init();
    sTrailFxPool = new VITrailFx[16];
    for (int i = 0; i < 16; i++)
        sFreeTrailFx.AddTail(&sTrailFxPool[i]);
    return 0;
}
