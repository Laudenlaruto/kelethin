// srs/VIPrimBuffer.

#include "viprimbuffer.h"

struct VIPrim {
    int count;
    int unknown4[6];
};

int VIPrimBuffer::GetNumTriangles() const
{
    int total = 0;
    if (type)
        return -1;
    for (int i = 0; i < numStrips; i++)
        total += strips[i].count - 2;
    return total;
}
