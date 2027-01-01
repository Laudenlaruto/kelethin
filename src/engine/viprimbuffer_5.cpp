// srs/VIPrimBuffer.

#include "viprimbuffer.h"

int VIPrimBuffer::BeginMaterial(int material)
{
    materials[numMaterials].material = material;
    materials[numMaterials].start = numQWords;
    materials[numMaterials].size = 0;
    materials[numMaterials].strips = 0;
    return 0;
}
