// VIWndEdit carriage return key.
#include "viwndedit.h"

extern unsigned char sKeyMap[];

void VIWndEdit::EnableCr(int on)
{
    unsigned char *keys = sKeyMap;
    multiline = on;
    if (on)
        keys[0x40] = 6;
    else
        keys[0x40] = 0;
}
