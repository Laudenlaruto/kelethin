// srs/VIStation: showing the licence, fading out, and the message box.
#include "vistation.h"

void VIStation::DoEula()
{
    VIWnd *window = &eula;
    renderer.AddChild(window);
    current = window;
    window->SetVisible(true);
    windows.SetFocus(window, true);
}

void VIStation::End()
{
    running = 0;
    fader.Begin(1.0f, 0.5f);
}

void VIStation::ConsolePrint(const unsigned short *text)
{
    VIGUIDialog *box = renderer.dialog;
    if (box) {
        box->Show("Message", 0);
        box->SetText(text, false);
    }
}
