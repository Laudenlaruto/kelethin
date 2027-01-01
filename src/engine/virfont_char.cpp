// VIRFont: the picture and palette of a character.

#include "virfont.h"
#include "viraster_types.h"

int VIRFont::Palette(int &colors, VIPixelStore &pixelStore, unsigned char **to)
{
    if (!paletteSize)
        return -1;
    colors = paletteSize;
    pixelStore = paletteStore;
    *to = palette;
    return 0;
}

int VIRFont::BeginChar(unsigned short code, int &rowSize, unsigned char **to)
{
    Char *c = &chars[charCount];
    c->code = code;
    rowSize = c->size;
    *to = data + c->offset;
    return 0;
}
