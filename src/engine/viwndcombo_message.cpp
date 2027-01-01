// VIWndCombo: when its list has a new selection.
#include "viwidget.h"
#include "viwndcombo.h"

void VIWndCombo::OnMessage(VIWnd *from, int message, ptrint a, ptrint b)
{
    if (message == 295) {
        VIWndCombo *combo = (VIWndCombo *)b;
        if (combo == this) {
            VIWidget *list = combo->widget;
            list->SetListSelection(list->Selection());
        }
    } else {
        VIWnd::OnMessage(from, message, a, b);
    }
}
