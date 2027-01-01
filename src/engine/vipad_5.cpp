// srs/VIPad: analog stick scaling with a dead zone.
// Unlisted: matches with -G0 only (the float literals).
#include "vipad.h"

float VIPad::ScaleStick(unsigned char v)
{
    if (v < 0x58)
        return (0x58 - v) * (-1.0f / 88.0f);
    if (v >= 0xA8)
        return (v - 0xA7) * (1.0f / 88.0f);
    return 0.0f;
}
