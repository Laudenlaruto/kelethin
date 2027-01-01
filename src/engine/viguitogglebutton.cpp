// Small accessors of srs/VIGUIToggleButton.
#include "viguitogglebutton.h"

VIGUIToggleDataModel *VIGUIToggleButton::GetToggleDataModel()
{
    return (VIGUIToggleDataModel *)model;
}

void VIGUIToggleButton::SetToggleTexture(VIUITexId a0)
{
    mark = a0;
}

int VIGUIToggleButton::OnKeyDown(int a0)
{
    if (!model)
        return 0;
    if (a0 == 0xD || a0 == 0x86)
        Switch()->Toggle();
    return 0;
}
