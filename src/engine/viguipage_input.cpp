// VIGUIPage input forwarding to the selected object.
#define VIGUIPAGE_INLINE
#include "viguipage.h"

void VIGUIPage::OnKeyUp(int key)
{
    VIGUIObject *object = grid.GetSelectedObject();

    if (object) {
        object->OnKeyUp(key);
    }
}

void VIGUIPage::OnMessage(VIWnd *sender, int a, ptrint b, ptrint c)
{
    VIGUIObject *object = grid.GetSelectedObject();

    if (object) {
        object->HandleEvent(sender, a, b, c);
    }
}
