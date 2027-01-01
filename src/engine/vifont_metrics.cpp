// srs/VIFont: measuring text in the engine's own font.
#include "vidictionary.h"
#include "viraster_class.h"
#include "vifont.h"

extern "C" unsigned int VIHashResourceID(const char *name);

int VIFont::GetHeight(VIRaster *raster, VIDictionary *dictionary)
{
    int height = 0;
    if (dictionary) {
        static unsigned int ResourceID;
        int font;
        ResourceID = VIHashResourceID(sm_FontName);
        if (dictionary->FindTyped(ResourceID, VIRESOURCE_FONT, font))
            height = raster->GetPointSize(font);
    }
    return height;
}

int VIFont::GetStringWidth(VIRaster *raster, VIDictionary *dictionary, const char *text)
{
    int width = 0;
    if (dictionary) {
        static unsigned int ResourceID;
        int font;
        ResourceID = VIHashResourceID(sm_FontName);
        if (dictionary->FindTyped(ResourceID, VIRESOURCE_FONT, font))
            width = raster->GetStringWidth(font, text);
    }
    return width;
}

int VIFont::GetStringWidth(VIRaster *raster, VIDictionary *dictionary, const unsigned short *text)
{
    int width = 0;
    if (dictionary) {
        static unsigned int ResourceID;
        int font;
        ResourceID = VIHashResourceID(sm_FontName);
        if (dictionary->FindTyped(ResourceID, VIRESOURCE_FONT, font))
            width = raster->GetStringWidth(font, text);
    }
    return width;
}

int VIFont::GetCharacterWidth(VIRaster *raster, VIDictionary *dictionary, unsigned short character)
{
    int width = 0;
    if (dictionary) {
        static unsigned int ResourceID;
        int font;
        ResourceID = VIHashResourceID(sm_FontName);
        if (dictionary->FindTyped(ResourceID, VIRESOURCE_FONT, font))
            width = raster->GetWidth(font, character);
    }
    return width;
}
