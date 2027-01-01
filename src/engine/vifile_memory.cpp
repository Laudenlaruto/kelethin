// srs/VIFile: files that lie in memory.
#include "vifile.h"

int VIFile::MemorySeek(long offset, SeekOrigin origin)
{
    if (origin == 1)
        position = offset;
    else if (origin == 0)
        position = position + offset;
    else if (origin == 2)
        position = length + offset;
    else
        return -1;
    if (position < 0 || position >= length)
        return -1;
    atEnd = 0;
    return 0;
}
