// Small members of srs/VIFont.

#include "viparticle.h"
#include "vifont.h"

VIFont::VIFont()
{
    color.r = 1.0f;
    color.g = 1.0f;
    color.b = 1.0f;
    color.a = 1.0f;
}

void VIFont::SetTextColor(const VIColor32F &a0)
{
    color = a0;
}

int uint16_compare(const void *a0, const void *a1)
{
    return *(const unsigned short *)a0 - *(const unsigned short *)a1;
}
