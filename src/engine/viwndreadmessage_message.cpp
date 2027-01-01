// VIWndReadMessage: opening its message, and its keys.
#include "viwndmessage.h"

void VIWndReadMessage::OnMessage(VIWnd *from, int message, ptrint a, ptrint b)
{
    if (message == VIWND_CHANGEFOCUS) {
        VIWndReadMessage *wnd = (VIWndReadMessage *)b;
        if (wnd == this) {
            wnd->window.Close(true);
            VIUI *ui = mUI;
            wnd->window.Init(ui, VIVect2I(0, 0), VIVect2I(320, 246), 440, 10, 0);
            wnd->window.SetTitle(mUI->GetString(789));
            wnd->window.Open(false);
            wnd->changed = 1;
        }
    }
}

void VIWndReadMessage::OnKeyDown(int key)
{
    switch (key) {
    case 138:
        Prev();
        break;
    case 139:
        Next();
        break;
    case 132:
        mUI->SoundPlay(VIUISOUND_BACK);
        Leave();
        break;
    }
}
