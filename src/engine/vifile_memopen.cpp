// VIFile::MemoryOpen.
#include "vifile.h"

int VIFile::MemoryOpen(const void *data, long size, int newMode, long newLength)
{
    mode = newMode;
    if (!(newMode & 7)) {
        return -1;
    }
    limit = size;
    memory = (char *)data;
    length = newLength;
    if (newMode & 8) {
        length = 0;
        position = 0;
    } else if ((newMode & 0x10) && (newMode & 6)) {
        position = newLength;
    } else {
        position = 0;
    }
    atEnd = 0;
    return 0;
}
