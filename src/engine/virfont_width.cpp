// VIRFont: how wide a character is, the slots of its cache, and the size of its data.

#include "../ptrint.h"
#include "visurface.h"
#include "viraster_class.h"
#include "virfont.h"
#include "viraster_types.h"

extern "C" void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);

// The index of a character of the font (they are in order), or -1: the one in virfont_findchar.cpp again,
// which retail expands here.
int VIRFont::FindChar(const unsigned short code)
{
    int low = 0;
    int high = charCount - 1;
    int mid;

    while (low <= high) {
        mid = (low + high) >> 1;
        unsigned short c = chars[mid].code;
        if (c == code)
            break;
        if (code < chars[mid].code)
            high = mid - 1;
        else
            low = mid + 1;
    }
    return low <= high ? mid : -1;
}

int VIRFont::GetWidth(char c)
{
    int width = 0;
    int index = FindChar(c);
    if (index < 0) {
        index = FindChar('?');
        if (index < 0)
            return -1;
    }
    width += chars[index].width;
    return width;
}

int VIRFont::GetWidth(unsigned short c)
{
    int width = 0;
    int index = FindChar(c);
    if (index < 0) {
        index = FindChar('?');
        if (index < 0)
            return -1;
    }
    width += chars[index].width;
    return width;
}

int VIRFont::GetStringWidth(const char *text, int spacing)
{
    int width = 0;
    while (*text) {
        int index = FindChar((unsigned char)*text);
        if (index < 0) {
            index = FindChar('?');
            if (index < 0)
                return -1;
        }
        width += chars[index].width + spacing;
        text++;
    }
    return width;
}

int VIRFont::GetStringWidth(const unsigned short *text, int spacing)
{
    int width = 0;
    while (*text) {
        int index = FindChar(*text);
        if (index < 0) {
            index = FindChar('?');
            if (index < 0)
                return -1;
        }
        width += chars[index].width + spacing;
        text++;
    }
    return width;
}

int VIRFont::ResetCache(VIRaster &raster)
{
    VISurface *target = raster.Surface(surface);
    int colors;
    unsigned char *data;
    VIPixelStore pixels;
    if (target->LockPalette(colors, pixels, &data) < 0)
        return -1;
    memcpy(data, palette, (paletteSize < colors ? paletteSize : colors) * 4);
    if (target->UnlockPalette() < 0)
        return -1;
    firstSlot = -1;
    lastSlot = -1;
    int i;
    for (i = 0; i < slotCount; i++) {
        slots[i].character = -1;
        if (i != 0) {
            slots[i].previous = i - 1;
        } else {
            firstSlot = i;
            slots[i].previous = -1;
        }
        if (i != slotCount - 1) {
            slots[i].next = i + 1;
        } else {
            lastSlot = i;
            slots[i].next = -1;
        }
    }
    for (i = 0; i < charCount; i++)
        chars[i].slot = -1;
    return 0;
}

// The bytes are the widths of the characters.
int VIRFont::CalcDataSize(unsigned char *widths)
{
    chars = 0;
    slots = (Slot *)(maxChars * sizeof(Char));
    size = (ptrint)slots + maxSlots * sizeof(Slot);
    bits = (unsigned char *)(ptrint)size;
    for (int i = 0; i < maxChars; i++) {
        int bytes;
        switch (store) {
        case 0:
            if (widths[i] & 1)
                bytes = (widths[i] >> 1) + 1;
            else
                bytes = widths[i] >> 1;
            break;
        case 1:
            bytes = widths[i];
            break;
        case 4:
            bytes = widths[i] * 3;
            break;
        case 5:
            bytes = widths[i] * 2;
            break;
        case 2:
        case 3:
        case 6:
            bytes = widths[i] * 4;
            break;
        default:
            return -1;
        }
        size += bytes * height;
    }
    palette = (unsigned char *)(ptrint)size;
    if (paletteSize) {
        if (paletteStore != VIPIXELS_32)
            return -1;
        size += paletteSize * 4;
    }
    return 0;
}
