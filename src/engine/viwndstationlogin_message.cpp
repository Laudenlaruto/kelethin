// VIWndStationLogin: what its text field and the window of the error tell it.
#pragma implementation "viwndstationlogin.h"
#include "viwndstationlogin.h"

void VIWndStationLogin::OnMessage(VIWnd *from, int message, ptrint value, ptrint extra)
{
    switch (message) {
    case 295:
        if ((VIWnd *)extra == this && (VIWndEdit *)value != edit) {
            window.Init(mUI, VIVect2I(0, 0), VIVect2I(320, 224), 300, 7, 0);
            window.Open(false);
        }
        break;
    case 259:
        edit->SetVisible(false);
        SetFocus(this, true);
        switch (item) {
        case 0:
            VIString::str16to8(login, sizeof(login), edit->text);
            break;
        case 1:
            VIString::str16to8(password, sizeof(password), edit->text);
            break;
        }
        break;
    case 260:
        edit->SetVisible(false);
        SetFocus(this, true);
        break;
    default:
        VIWnd::OnMessage(from, message, value, extra);
        break;
    }
}
