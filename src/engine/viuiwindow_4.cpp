// srs/VIUIWindow.
#include "viuiwindow.h"

void VIUIWindow::SetTitle(const unsigned short *text)
{
    int height = text ? 24 : 18;
    size.y = size.y - titleHeight * 2 + height * 2;
    titleHeight = height;
    VIString::str16to8(title, sizeof(title), text);
}
