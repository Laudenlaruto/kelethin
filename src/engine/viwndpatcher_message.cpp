// VIWndPatcher message popup.
#include "viwndpatcher.h"

void VIWndPatcher::ShowPatchMessage()
{
    selection = 1;
    VIWnd *shown = &readMessage;
    shown->SetVisible(true);
    SetFocus(shown, true);
    UI()->SoundPlay(VIUISOUND_ALERT);
}
