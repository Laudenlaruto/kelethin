// srs/VIRFont.

#include "virfont.h"

int VIRFont::CalcMaxWidth(int count, unsigned char *widths)
{
    maxWidth = 0;
    for (int i = 0; i < count; i++)
        maxWidth = widths[i] < maxWidth ? maxWidth : widths[i];
    return 0;
}
