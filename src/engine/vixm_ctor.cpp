// VIXm constructor.
#define VISOUND_CTOR
#include "visounddevice.h"

VIXm::VIXm()
    : VISound(XM)
{
    data = 0;
    samples = 0;
    spuAddress = 0;
    xmAddress = 0;
    repeat = 0;
}
