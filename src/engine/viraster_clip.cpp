// VIRaster::CalcClipToScreen: from the corners of the view (-1 to 1) to the points of the picture.
#include "vimath.h"
#include "viraster_class.h"

// In the scratchpad.
// PC64: addresses in the PS2's scratchpad
#define SPR_CLIP_TO_SCREEN ((VIMatrix44 *)0x700000C0)
#define SPR_CLIP(i, j) (*(float *)(0x700000C0 + 16 * (i) + 4 * (j)))

int VIRaster::CalcClipToScreen()
{
    SPR_CLIP_TO_SCREEN->Identity();
    SPR_CLIP(0, 0) = viewWidth * 0.5f;
    SPR_CLIP(1, 1) = -(float)viewHeight * 0.5f;
    SPR_CLIP(3, 0) = 2048.0f - width * 0.5f + viewWidth * 0.5f + viewX;
    SPR_CLIP(3, 1) = 2048.0f - height * 0.5f + viewHeight * 0.5f + viewY;
    SPR_CLIP(2, 2) = (nearZ - farZ) * 0.5f;
    SPR_CLIP(3, 2) = (farZ - nearZ) * 0.5f + nearZ + zBias;
    return 0;
}
