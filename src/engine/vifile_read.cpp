// VIFile: reading and writing, from the disc or the memory.
#include "../ptrint.h"
#include "vifile.h"

int VIFile::Read(void *to, int count)
{
    if (handle >= 0)
        return BufferedRead(to, count) == count ? 0 : -1;
    if (memory)
        return MemoryRead(to, count);
    if (pieces)
        return MemorySegmRead(to, count);
    return -1;
}

int VIFile::Write(const void *from, int count)
{
    if (handle >= 0)
        return BufferedWrite(from, count) == count ? 0 : -1;
    if (memory)
        return MemoryWrite(from, count);
    if (pieces)
        return MemorySegmWrite(from, count);
    return -1;
}

// Whole sectors from the disc straight to their place; from the memory at once.
int VIFile::ReadAsynch(long at, void *to, int count)
{
    if (handle >= 0) {
        if (at & 2047)
            return -1;
        if (count & 2047)
            return -1;
        if ((ptrint)to & 15)
            return -1;
        if (CDSync(0))
            return -1;
        return CDRead((int)(at / 2048) + file.lsn, count / 2048, to, &readMode) ? 0 : -1;
    }
    if (memory) {
        if (MemorySeek(at, SEEK_BEGIN) < 0)
            return -1;
        return Read(to, count) < 0 ? -1 : 0;
    }
    return -1;
}

int VIFile::WriteAsynch(long at, void *from, int count)
{
    if (handle >= 0)
        return -1;
    if (memory) {
        if (MemorySeek(at, SEEK_BEGIN) < 0)
            return -1;
        return Write(from, count) < 0 ? -1 : 0;
    }
    return -1;
}
