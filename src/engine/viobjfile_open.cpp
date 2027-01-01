// VIObjFile: opening and closing an object file.
#include "vifile.h"
#include "viobjfile.h"

int VIObjFile::Open(const char *name, FileMode newMode)
{
    if (open)
        Close();
    int flags;
    if (newMode == READ)
        flags = 0x21;
    else if (newMode == WRITE)
        flags = 0x32;
    else
        flags = 0x2A;
    if (file.Open(name, flags) < 0)
        return -1;
    mode = newMode;
    open = 1;
    return PostOpen();
}

int VIObjFile::Open(void *data, long size, long limit, FileMode newMode)
{
    if (open)
        Close();
    int flags;
    if (newMode == READ)
        flags = 0x21;
    else if (newMode == WRITE)
        flags = 0x32;
    else
        flags = 0x2A;
    if (file.Open(data, size, flags, limit) < 0)
        return -1;
    mode = newMode;
    open = 1;
    return PostOpen();
}

int VIObjFile::Open(int count, VIFile::MemSegm *segments, long limit, FileMode newMode)
{
    if (open)
        Close();
    int flags;
    if (newMode == READ)
        flags = 0x21;
    else if (newMode == WRITE)
        flags = 0x32;
    else
        flags = 0x2A;
    if (file.Open(count, segments, flags, limit) < 0)
        return -1;
    mode = newMode;
    open = 1;
    return PostOpen();
}

int VIObjFile::Close()
{
    if (!open)
        return -1;
    if (writingObject) {
        while (current != -1)
            WriteEnd();
    }
    Flush();
    file.Close();
    open = 0;
    canWrite = 0;
    canRead = 0;
    writingObject = 0;
    readingObject = 0;
    writing = 0;
    reading = 0;
    inDirectory = 0;
    current = -1;
    return 0;
}
