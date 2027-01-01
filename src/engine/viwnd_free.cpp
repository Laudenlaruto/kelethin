// Windows that give back what they made: VIWndOptions; and VIWndStationLogin's constructor.
#include "viwndconnect.h"
#include "viwndoptions.h"
#include "viwndstationlogin.h"

extern "C" char *strcpy(char *to, const char *from);

void VIWndOptions::Free()
{
    VIWndMessage *box = &message;
    if (box->parent == this) {
        RemoveChild(box);
        box->Free();
    }
    if (child) {
        RemoveChild(child);
        child = 0;
    }
    music.Free();
}

VIWndStationLogin::VIWndStationLogin()
{
    edit = 0;
    strcpy(login, "joe");
    strcpy(password, "schmoe");
}
