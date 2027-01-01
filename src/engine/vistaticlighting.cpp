// Small members of srs/VIStaticLighting.
#include "viscene.h"

class VIRaster;
class VIDictionary;

int VIStaticLighting::Init(int a0)
{
    return ((VIArray<int> *)&buffers)->Init(a0) < 0 ? -1 : 0;
}

int VIStaticLighting::Clear(VIRaster &a0, VIDictionary &a1)
{
    return ReleaseResources(a0, a1);
}
