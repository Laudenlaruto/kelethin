// srs/VIUIWindow.
#include "viuiwindow.h"

extern "C" char *strcpy(char *dest, const char *source);

void VIUIWindow::SetTitle(const char *text)
{
    int height = text ? 24 : 18;
    size.y = size.y - titleHeight * 2 + height * 2;
    titleHeight = height;
    strcpy(title, text);
}
