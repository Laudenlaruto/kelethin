// VIFont and VIUI: strings on the screen.
#include "vimath.h"
#include "vicolor.h"
#include "vidictionary.h"
#include "viraster_class.h"
#include "vifont.h"

extern "C" unsigned int VIHashResourceID(const char *name);

// Each function has its own static.
extern unsigned int sResourceID_1491 __asm__("ResourceID.1491");
extern unsigned int sResourceID_1495 __asm__("ResourceID.1495");
extern unsigned int sResourceID_1499 __asm__("ResourceID.1499");
extern unsigned int sResourceID_1503 __asm__("ResourceID.1503");

int VIFont::DrawString(VIRaster *raster, VIDictionary *dictionary, const unsigned short *text, int x, int y)
{
    if (dictionary) {
        int font;
        sResourceID_1491 = VIHashResourceID(sm_FontName);
        if (dictionary->FindTyped(sResourceID_1491, VIRESOURCE_FONT, font))
            raster->DrawString(font, VIVect2I(x, y), color, text);
    }
    return 0;
}

int VIFont::DrawString(VIRaster *raster, VIDictionary *dictionary, const char *text, int x, int y)
{
    if (dictionary) {
        int font;
        sResourceID_1495 = VIHashResourceID(sm_FontName);
        if (dictionary->FindTyped(sResourceID_1495, VIRESOURCE_FONT, font))
            raster->DrawString(font, VIVect2I(x, y), color, text);
    }
    return 0;
}

int VIFont::DrawCenteredString(VIRaster *raster, VIDictionary *dictionary, const unsigned short *text, int x, int y, unsigned int width)
{
    if (dictionary) {
        int font;
        sResourceID_1499 = VIHashResourceID(sm_FontName);
        if (dictionary->FindTyped(sResourceID_1499, VIRESOURCE_FONT, font))
            raster->DrawCenteredString(font, VIVect2I(x, y), color, text, width);
    }
    return 0;
}

int VIFont::DrawCenteredString(VIRaster *raster, VIDictionary *dictionary, const char *text, int x, int y, unsigned int width)
{
    if (dictionary) {
        int font;
        sResourceID_1503 = VIHashResourceID(sm_FontName);
        if (dictionary->FindTyped(sResourceID_1503, VIRESOURCE_FONT, font))
            raster->DrawCenteredString(font, VIVect2I(x, y), color, text, width);
    }
    return 0;
}
