// VIObjFile::Append: the objects of another file written behind the own ones.
// Retail expands the small functions before it, except Close in Open: that one is defined later, which is the order
// of the original file. They are second copies (viobjfile.cpp, viobjfile_open.cpp, viobjfile_blocks.cpp, viobjfile_5.cpp,
// viclear_dtors.cpp have the listed ones).
#include "vifile.h"
#include "viobjfile.h"

VIObjFile::VIObjFile()
{
    ResetState();
}

VIObjFile::~VIObjFile()
{
    if (open)
        Close();
}

int VIObjFile::ResetState()
{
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

int VIObjFile::NumObjects()
{
    return header.numObjects;
}

int VIObjFile::Append(const char *name)
{
    VIObjFile other;
    unsigned long at;
    unsigned int size;

    if (!open || mode == READ)
        return -1;
    if (other.Open(name, READ) < 0)
        return -1;
    for (int i = 0; i < other.NumObjects(); i++) {
        if (Copy(other, at, size) < 0)
            return -1;
    }
    if (other.Close() < 0)
        return -1;
    return 0;
}
