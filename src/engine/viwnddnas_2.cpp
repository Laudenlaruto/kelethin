// srs/VIWndDnas.
#include "viwnddnas.h"

void VIWndDnas::OnKeyDown(int key)
{
    if (key == 0xD || key == 0x86)
        SetFocus(0, true);
}
