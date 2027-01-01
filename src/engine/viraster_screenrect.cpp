// VIRaster::CalcCenteredStringScreenRect: where DrawCenteredString() would draw a text.
#define VIVECT4_PROJECT
#include "vimath.h"
#include "vicontainers.h"
#include "vicolor.h"
#include "viraster_types.h"
#include "virfont.h"
#include "viraster_class.h"

class VIRaster;

// PC64: addresses in the PS2's scratchpad
#define VIEW (*(VIMatrix44 *)0x70000000)
#define SCREEN (*(VIMatrix44 *)0x70000040)

int VIRaster::CalcCenteredStringScreenRect(int index, const VIVect3 &at, const char *text, VIRect &rect)
{
    VIVect4 point;
    VIVect2I place;
    VIRFont *font = fonts[index];
    point = at * VIEW;
    point = point * SCREEN;
    float scale = 1.0f / point[3];
    float halfWidth = width >> 1;
    float halfHeight = height >> 1;
    point *= scale;
    place[0] = (int)(point[0] * halfWidth + halfWidth);
    place[1] = (int)(-point[1] * halfHeight + halfHeight);
    int length = font->GetStringWidth(text, 1);
    rect.min.Set(place[0] - (length >> 1), place[1]);
    rect.min[1] -= font->height >> 1;
    rect.max = rect.min;
    rect.max[0] += length;
    rect.max[1] += font->height;
    return 0;
}
