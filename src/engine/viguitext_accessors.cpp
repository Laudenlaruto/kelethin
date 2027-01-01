// Small members of srs/VIGUIText.
#include "viguitext.h"

void VIGUIText::SetMaxChars(int a0)
{
    if (a0 >= -1) {
        maxChars = a0;
    }
}

void VIGUIText::SetEditLabel(const char *a0)
{
    if (a0)
        label.SetString(a0);
}

void VIGUIText::SetTextColor(VIColor32F a0)
{
    color = a0;
}

void VIGUIText::SetRollColor(VIColor32F a0)
{
    rollColor = a0;
}

VIColor32F VIGUIText::GetTextColor()
{
    return color;
}

VIColor32F VIGUIText::GetRollColor()
{
    return rollColor;
}
