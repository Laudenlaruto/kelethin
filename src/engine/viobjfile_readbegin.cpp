// VIObjFile: the object that begins at a place in the file.
#include "vifile.h"
#include "viobjfile.h"

int VIObjFile::ReadBegin(unsigned long at, unsigned short &type, unsigned short &version)
{
    unsigned long size;
    unsigned int count;
    if (canRead && !writingObject && !readingObject) {
        current = -1;
        file.Seek(at, VIFile::SEEK_BEGIN);
        if (ReadBegin(type, version, size, count) >= 0)
            return 0;
    }
    return -1;
}
