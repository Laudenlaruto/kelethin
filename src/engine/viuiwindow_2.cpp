// srs/VIUIWindow.
#include "viuiwindow.h"

void VIUIWindow::CopyAsteriks(unsigned short *out, int length, int max)
{
    int count = max < length ? max : length;
    for (int i = 0; i < count; i++)
        *out++ = '*';
}
