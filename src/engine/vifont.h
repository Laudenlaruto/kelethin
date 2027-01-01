// VIFont: a font with a colour, for the windows; what draws is the renderer's VIRFont.
#ifndef VIFONT_H
#define VIFONT_H

#include "vicolor.h"

class VIDictionary;
class VIRaster;

class VIFont {
public:
    VIFont();
    int FontLoaded(VIDictionary *dictionary);
    void SetTextColor(const VIColor32 &newColor);
    void SetTextColor(const VIColor32F &newColor);
    int GetHeight(VIRaster *raster, VIDictionary *dictionary);
    int GetCharacterWidth(VIRaster *raster, VIDictionary *dictionary, unsigned short character);
    int GetStringWidth(VIRaster *raster, VIDictionary *dictionary, const char *text);
    int GetStringWidth(VIRaster *raster, VIDictionary *dictionary, const unsigned short *text);
    int DrawString(VIRaster *raster, VIDictionary *dictionary, const char *text, int x, int y);
    int DrawString(VIRaster *raster, VIDictionary *dictionary, const unsigned short *text, int x, int y);
    int DrawCenteredString(VIRaster *raster, VIDictionary *dictionary, const char *text, int x, int y, unsigned int width);
    int DrawCenteredString(VIRaster *raster, VIDictionary *dictionary, const unsigned short *text, int x, int y, unsigned int width);
    static unsigned long SjisToJis(unsigned long code);

    static char sm_FontName[];

    VIColor32F color;           // 0x00
};

#endif
