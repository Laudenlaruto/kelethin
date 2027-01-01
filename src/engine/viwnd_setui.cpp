// VIWnd UI selection.
#include "viwnd.h"

class VIUI;

void VISetWindowUI(VIUI *ui)
{
    VIWnd::mFocus = 0;
    VIWnd::mUI = ui;
}
