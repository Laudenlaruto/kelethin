// srs/VIGUIDialog: the message box's text.
#include "viguidialog.h"

extern "C" {
void *memset(void *to, int value, __SIZE_TYPE__ size);
char *strcpy(char *to, const char *from);
}

void VIGUIDialog::SetText(const unsigned short *newText, bool flag)
{
    if (newText) {
        memset(text, 0, sizeof(text));
        VIString::strcpy16(text, sizeof(text), newText);
        lines = window.CountLines(text, 320);
        scroll = 0;
    }
    waiting = flag;
}

void VIGUIDialog::Show(const char *title, const char *newSound)
{
    if (title && *title)
        window.SetTitle(title);
    if (newSound)
        strcpy(action, newSound);
    else
        memset(action, 0, sizeof(action));
    window.Open(false);
}
