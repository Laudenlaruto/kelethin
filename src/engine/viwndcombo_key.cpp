// VIWndCombo: the keys of its open list.
#pragma implementation "viwndcombo.h"
#include "viwidget.h"
#include "viwndcombo.h"

void VIWndCombo::OnKeyDown(int key)
{
    switch (key) {
    case 138:
        widget->SetListSelection(widget->ListSelection() - 1);
        break;
    case 139:
        widget->SetListSelection(widget->ListSelection() + 1);
        break;
    case 132:
        parent->OnMessage(this, 308, 0, 0);
        break;
    case 134:
        widget->SetSelection(widget->ListSelection());
        parent->OnMessage(this, 308, 0, 0);
        break;
    }
}
