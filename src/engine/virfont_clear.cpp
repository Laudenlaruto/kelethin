// VIRFont::Clear.

#include "virfont.h"

int VIRFont::Clear()
{
    delete[] data;
    locked = 0;
    store = VIPIXELS_8;
    paletteStore = VIPIXELS_32;
    surface = -1;
    material = -1;
    height = 0;
    maxWidth = 0;
    charCount = 0;
    maxChars = 0;
    slotCount = 0;
    maxSlots = 0;
    paletteSize = 0;
    firstSlot = -1;
    lastSlot = -1;
    chars = 0;
    slots = 0;
    palette = 0;
    bits = 0;
    size = 0;
    data = 0;
    return 0;
}
