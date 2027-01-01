// srs/VIRaster_16.

#include "viraster.h"

extern int D_011EDA84;          // texture swaps counter

int VIRaster::NumTextureSwaps()
{
    return D_011EDA84;
}
