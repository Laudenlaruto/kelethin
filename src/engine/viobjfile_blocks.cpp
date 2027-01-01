// srs/VIObjFile: the forms of its block functions that leave out what the caller does not need.
#include "vifile.h"
#include "viobjfile.h"

int VIObjFile::Flush()
{
    if (!open)
        return -1;
    if (!writingObject) {
        if (inDirectory)
            WriteFileHeader(0);
        file.Flush();
        return 0;
    }
    return -1;
}

int VIObjFile::WriteBegin(unsigned short type, unsigned short version)
{
    unsigned long position;
    return WriteBegin(type, version, position) < 0 ? -1 : 0;
}

int VIObjFile::WriteEnd()
{
    unsigned int size;
    return WriteEnd(size);
}

int VIObjFile::ReadBegin(unsigned short &type, unsigned short &version)
{
    unsigned long position;
    unsigned int size;
    return ReadBegin(type, version, position, size);
}

int VIObjFile::ReadString(char *text, unsigned short size)
{
    unsigned short length;
    if (ReadStringLength(length) < 0)
        return -1;
    return ReadStringBody(text, length, size) < 0 ? -1 : 0;
}
