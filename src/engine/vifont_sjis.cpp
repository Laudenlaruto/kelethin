// VIFont: from Shift-JIS to JIS.

#include "vifont.h"

unsigned long VIFont::SjisToJis(unsigned long code)
{
    unsigned long high = (code >> 8) & 255;
    unsigned long low = code & 255;
    if (high >= 129 && high < 160)
        high -= 129;
    else if (high >= 224 && high < 240)
        high -= 193;
    high *= 2;
    if (low >= 64 && low < 127) {
        low -= 64;
    } else if (low >= 128 && low < 159) {
        low -= 65;
    } else if (low >= 159 && low < 253) {
        low -= 159;
        high++;
    }
    return ((high + 1) << 8) + low + 0x2021;
}
