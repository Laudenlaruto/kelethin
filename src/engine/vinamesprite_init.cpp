// VINameSprite: Init.
#include "visprite.h"
#include "viraster_class.h"

extern "C" char *strncpy(char *to, const char *from, __SIZE_TYPE__ size);

int VINameSprite::Init(const char *newName, int newFont, const VIColor32F &newColor, VIRaster *raster)
{
    strncpy(name, newName, 31);
    name[31] = 0;
    color = newColor;
    font = newFont;
    if (raster && raster->ShareFont(newFont) < 0)
        return -1;
    return 0;
}
