// Small accessors of srs/VIRFont.

#include "virfont.h"

class VIRaster;

int VIRFont::IsPalettized()
{
    return paletteSize != 0;
}

VIPixelStore VIRFont::PixelStore()
{
    return store;
}

VIPixelStore VIRFont::PalettePixelStore()
{
    return paletteStore;
}

VIRFont::~VIRFont()
{
    Clear();
}

int VIRFont::EndChar()
{
    charCount++;
    return 0;
}

int VIRFont::Lock(VIRaster &raster)
{
    if (locked)
        return -1;
    locked = 1;
    return 0;
}
