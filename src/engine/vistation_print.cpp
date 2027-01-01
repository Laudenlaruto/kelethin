// srs/VIStation: printing to the console dialog.
#include "vistation.h"

extern const char D_011C3C20[]; // "Message"

void VIStation::ConsolePrint(const char *text)
{
    VIGUIDialog *dialog = renderer.dialog;
    if (dialog) {
        dialog->Show(D_011C3C20, 0);
        dialog->SetText(text, false);
    }
}
