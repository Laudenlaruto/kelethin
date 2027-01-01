// VIRFont: a font of so many letters, and where each letter's picture stands.

#include "../ptrint.h"
#include "virfont.h"
#include "viraster_types.h"

class VIRaster;
class VIDictionary;

int VIRFont::InitChars(unsigned char *widths)
{
    int offset = bits - data;
    for (int i = 0; i < maxChars; i++) {
        int pitch;
        switch (store) {
        case 0:
            if (widths[i] & 1)
                pitch = (widths[i] >> 1) + 1;
            else
                pitch = widths[i] >> 1;
            break;
        case 1:
            pitch = widths[i];
            break;
        case 4:
            pitch = widths[i] * 3;
            break;
        case 5:
            pitch = widths[i] * 2;
            break;
        case 2:
            pitch = widths[i] * 4;
            break;
        case 3:
            pitch = widths[i] * 4;
            break;
        case 6:
            pitch = widths[i] * 4;
            break;
        default:
            return -1;
        }
        chars[i].size = pitch;
        chars[i].width = widths[i];
        chars[i].offset = offset;
        chars[i].slot = -1;
        offset += pitch * height;
    }
    return 0;
}

int VIRFont::Init(VIRaster &raster, VIDictionary &dictionary, int newCount, unsigned char *widths, int newHeight, VIBitDepth depth, int opaque)
{
    height = newHeight;
    maxChars = newCount;
    if (CalcMaxWidth(newCount, widths) < 0)
        return -1;
    if (CreateResources(raster, dictionary, newCount, height, depth, opaque) < 0)
        return -1;
    if (CalcDataSize(widths) < 0)
        return -1;
    if (Allocate() < 0)
        return -1;
    chars = (Char *)(data + (ptrint)chars);
    slots = (Slot *)(data + (ptrint)slots);
    bits = data + (ptrint)bits;
    palette = data + (ptrint)palette;
    if (InitSlots(raster) < 0)
        return -1;
    return InitChars(widths) < 0 ? -1 : 0;
}
