// srs/VIUITextScroll: Init.
#include "viuitextscroll.h"

class VIUI;

int VIUITextScroll::Init(VIUI *ui, const VIVect2I &size, int a, int b, VIScrollStyle newStyle)
{
    style = newStyle;
    visibleWidth = a;
    return VIUIWindow::Init(ui, VIVect2I(), size, a, 1, b);
}
