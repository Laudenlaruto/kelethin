// srs/VIWndCombo.

#include "viwidget.h"
#include "viwndcombo.h"

int VIWndCombo::Init(VIWidget *source)
{
    widget = source;
    selection = source->Selection();
    widget->SetListSelection(widget->Selection());
    return 0;
}
