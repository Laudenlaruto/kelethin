// VIFile::MemorySegmSeek.
#include "vifile.h"

int VIFile::MemorySegmSeek(long offset, SeekOrigin origin)
{
    if (origin == SEEK_BEGIN) {
        position = offset;
    } else if (origin == SEEK_CURRENT) {
        position += offset;
    } else if (origin == SEEK_FROM_END) {
        position = length + offset;
    } else {
        return -1;
    }
    if (position < 0 || position >= length)
        return -1;
    MemorySegmCalcSegm();
    atEnd = 0;
    return 0;
}
