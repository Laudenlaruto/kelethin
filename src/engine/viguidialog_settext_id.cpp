// VIGUIDialog: SetText with a string of the string table.
#include "vistation.h"

extern "C" void *memset(void *p, int c, __SIZE_TYPE__ size);

void VIGUIDialog::SetText(int id, bool flag)
{
    VIStation *station = (VIStation *)renderer->GetAppPtr();
    VIUI *ui = &station->ui;
    if (station) {
        const unsigned short *string = ui->strings.GetString(id, ui->language);
        if (string) {
            memset(text, 0, sizeof(text));
            VIString::strcpy16(text, sizeof(text), string);
            lines = window.CountLines(text, 320);
            scroll = 0;
        }
        waiting = flag;
    }
}
