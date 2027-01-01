// VIGUIDialog::SetText.
#include "viguidialog.h"

void VIGUIDialog::SetText(const char *text, bool flag)
{
    if (text) {
        VIString::str8to16(this->text, 0x800, text);
        lines = window.CountLines(this->text, 0x140);
        scroll = 0;
    }
    waiting = flag;
}
