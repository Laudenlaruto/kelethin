// VIColorBuffer: giving its memory back.

#include "viprimbuffer.h"

int VIColorBuffer::Clear()
{
    if (memory)
        delete[] memory;
    locked = 0;
    primBuffer = -1;
    numMaterials = 0;
    numTags = 0;
    tagsMax = 0;
    numQWords = 0;
    qwordsMax = 0;
    materials = 0;
    tags = 0;
    data = 0;
    size = 0;
    memory = 0;
    return 0;
}
