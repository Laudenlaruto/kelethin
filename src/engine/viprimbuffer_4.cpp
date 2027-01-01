// srs/VIPrimBuffer.

#include "vimath.h"
#include "viprimbuffer.h"

int VIPrimBuffer::Weights(VIVect4 &weights)
{
    PrimWeights.x = weights.x;
    PrimWeights.y = weights.y;
    PrimWeights.z = weights.z;
    PrimWeights.w = weights.w;
    return 0;
}
