// VIWndStationLogin: the keys of the dialog.
#include "viwndstationlogin.h"

void VIWndStationLogin::OnKeyDown(int key)
{
    switch (key) {
    case 138:
        item = (item + 2) % 3;
        break;
    case 139:
        item = (item + 1) % 3;
        break;
    case 134:
        switch (item) {
        case 0:
        case 1:
            edit->visible = 1;
            SetFocus(edit, true);
            switch (item) {
            case 0:
                edit->SetText(login);
                return;
            case 1:
                edit->SetText(password);
                return;
            }
            break;
        case 2:
            SetFocus(0, true);
            break;
        }
        break;
    }
}
