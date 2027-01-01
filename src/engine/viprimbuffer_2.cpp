// srs/VIPrimBuffer.

#include "viprimbuffer.h"

int VIPrimBuffer::EndMaterial()
{
    materials[numMaterials].size = numQWords - materials[numMaterials].start;
    numMaterials++;
    return 0;
}
