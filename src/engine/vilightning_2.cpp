// srs/VIBoltHarmonic.
#include "vilightning.h"

int VIBoltHarmonic::Create(int newCount, float newSize, float newSpeed)
{
    count = newCount;
    speed = newSpeed;
    size = newSize;
    phase = 0;
    GenerateSamples(0);
    GenerateSamples(1);
    return 0;
}
