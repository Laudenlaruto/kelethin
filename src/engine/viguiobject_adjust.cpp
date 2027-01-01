// One-step position easing of srs/VIGUIObject towards its focused or unfocused position. The
#include "viguiobject.h"

void VIGUIObject::AdjustX()
{
    switch (selectEffect) {
    case 0:
        break;
    case 1:
        if (selected)
            targetX = selectedX;
        else
            targetX = restX;
        if (x != targetX) {
            if (x < targetX)
                x++;
            else
                x--;
        }
        break;
    }
}
