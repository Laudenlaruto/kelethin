// srs/VICollBuffer.

#include "vicollide.h"

extern "C" float powf(float x, float y);

int VICollBuffer::SetPacking(int packing)
{
    scale = 1.0f / powf(2.0f, (float)packing);
    return 0;
}
