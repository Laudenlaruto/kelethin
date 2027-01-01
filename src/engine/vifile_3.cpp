// srs/VIFile.
#include "vifile.h"

int VIFile::Open(const void *data, long size, int mode, long offset)
{
    return MemoryOpen(data, size, mode, offset);
}

int VIFile::Open(int count, MemSegm *segments, int mode, long offset)
{
    return MemorySegmOpen(count, segments, mode, offset);
}
