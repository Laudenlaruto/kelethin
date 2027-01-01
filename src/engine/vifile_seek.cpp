// VIFile::Seek.
#include "vifile.h"

int VIFile::Seek(long offset, SeekOrigin origin)
{
    if (handle >= 0)
        return BufferedSeek(offset, origin);
    if (memory)
        return MemorySeek(offset, origin);
    if (pieces)
        return MemorySegmSeek(offset, origin);
    return -1;
}
