// VIWndStationLogin::Init.
#include "viwndstationlogin.h"

#ifndef FAYDARK_PC
void *operator new(__SIZE_TYPE__) throw();
#endif

// Adds the edit field at (32, 190).
int VIWndStationLogin::Init()
{
    VIWndEdit *field = new VIWndEdit;
    field->SetLeftTop(VIVect2I(0x20, 0xBE));
    edit = field;
    field->SetVisible(false);
    AddChild(field);
    item = 2;
    return 0;
}
