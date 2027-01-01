// srs/VIObjFile.
#include "viobjfile.h"

int VIObjFile::NumSubObjects()
{
    if (current < 0)
        return -1;
    return chunk[current].numObjects;
}

int VIObjFile::ObjectSize()
{
    if (current < 0)
        return 0;
    return chunk[current].size;
}

int VIObjFile::ObjectType()
{
    if (current < 0)
        return 0;
    return chunk[current].type;
}

unsigned int VIObjFile::ObjectVersion()
{
    if (current < 0)
        return 0;
    return chunk[current].version;
}
