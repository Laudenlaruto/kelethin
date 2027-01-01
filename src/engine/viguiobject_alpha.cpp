// srs/VIGUIObject: stepping the alpha towards its target.
#include "viguiobject.h"

void VIGUIObject::AdjustAlpha()
{
    switch (selectEffect) {
    case 2:
        if (selected)
            targetAlpha = selectedAlpha;
        else
            targetAlpha = restAlpha;
        if (alpha != targetAlpha) {
            if (alpha < targetAlpha)
                alpha += alphaStep;
            else
                alpha -= alphaStep;
        }
        break;
    case 3:
        if (alpha != targetAlpha) {
            if (alpha < targetAlpha)
                alpha += alphaStep;
            else
                alpha -= alphaStep;
        }
        break;
    }
}
