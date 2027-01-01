// Small accessors of srs/VIUITextScroll.
#include "viuitextscroll.h"

#include "viparticle.h"

void VIUITextScroll::SetOn(int a0)
{
    on = a0;
}

int VIUITextScroll::Reset()
{
    direction = 1;
    wait = 0x1E;
    offset = 0;
    return 0;
}

int VIUITextScroll::TextScroll(const unsigned short *a0, VIUICOLOR a1, int a2)
{
    return TextScroll(a0, colors[a1], a2);
}
