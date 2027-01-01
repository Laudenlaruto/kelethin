// Small accessors of srs/VIWndEula.
#include "viwndeula.h"

void VIWndEula::OnKeyUp(int a0)
{
    repeatDelay = 0;
}

void VIWndEula::Free()
{
    if (text) {
        delete[] text;
        text = 0;
    }
}
