// srs/VIFader.
#include "vifader.h"

void VIFader::Begin(float to, float time)
{
    if (time == 0.0f) {
        target = to;
        value = to;
        rate = 0.0f;
    } else {
        target = to;
        rate = (to - value) / time;
    }
}
