// srs/VIWndEdit.
#pragma implementation "viwndedit.h"
#include "viwndedit.h"
#include "vistring.h"

void VIWndEdit::SetTitle(const unsigned short *text)
{
    title[0] = 0;
    VIString::strcpy16(title, 0x80, text);
}

void VIWndEdit::SetTitle(const char *text)
{
    title[0] = 0;
    VIString::str8to16(title, 0x80, text);
}

void VIWndEdit::SetCenter(const VIVect2I &center)
{
    leftTop.x = center.x - 0xE2;
    leftTop.y = center.y - ((displayRows * 17 + 0xCB) >> 1);
}
