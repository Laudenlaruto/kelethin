// srs/VITimeOfDay.
#include "vistring.h"
#include "vitimeofday.h"

int VITimeOfDay::GetLocalTime(unsigned short *buffer, int size)
{
    char text[0x40];
    GetLocalTime(text, sizeof(text));
    VIString::str8to16(buffer, size, text);
    return 0;
}
