// Small accessors of srs/VIGUIDialog.
#include "viguidialog.h"

void VIGUIDialog::UnLock()
{
    question = 0;
}

void VIGUIDialog::OnKeyUp(int a0)
{
}

void VIGUIDialog::OnMessage(VIWnd * a0, int a1, ptrint a2, ptrint a3)
{
}

void VIGUIDialog::Lock()
{
    question = 1;
}

void VIGUIDialog::Hide()
{
    window.Close(false);
}

int VIGUIDialog::IsOpen()
{
    return window.IsOpening() || window.IsOpen();
}

void VIGUIDialog::Show(const unsigned short *a0, const char *a1)
{
    char buf[0x400];
    VIString::str16to8(buf, 0x400, a0);
    Show(buf, a1);
}
