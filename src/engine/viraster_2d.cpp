// VIRaster::Begin2D: from here on, what is drawn has its place on the screen.
#define VIMATRIX44_CTOR
#include "vimath.h"
#include "viraster_class.h"

extern "C" void sceVu0CopyMatrix(VIMatrix44 *to, const VIMatrix44 *from);

struct _sceDmaTag;

// PC64: addresses in the PS2's scratchpad
#define SPR_MODELVIEW ((VIMatrix44 *)0x70000000)
#define SPR_PROJECTION ((VIMatrix44 *)0x70000040)

int VIRaster::Begin2D()
{
    VIMatrix44 matrix;
    if (microcode != MICRO_RASTER)
        UploadRasterMicro(&dmaTag);
    Store2D();
    matrix.Identity();
    sceVu0CopyMatrix(SPR_MODELVIEW, &matrix);
    matrix.row[3].z = -0.999999f;
    sceVu0CopyMatrix(SPR_PROJECTION, &matrix);
    lightsDirty = 1;
    return 0;
}
