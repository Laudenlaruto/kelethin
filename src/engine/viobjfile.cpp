// Small accessors of srs/VIObjFile.
#include "vifile.h"
#include "viobjfile.h"

int VIObjFile::NumObjects()
{
    return header.numObjects;
}

int VIObjFile::FileType()
{
    return header.fileType;
}

int VIObjFile::FileType(unsigned int a0)
{
    header.fileType = a0;
    return 0;
}

int VIObjFile::ResetState()
{
    current = -1;
    canWrite = 0;
    canRead = 0;
    writingObject = 0;
    readingObject = 0;
    writing = 0;
    reading = 0;
    inDirectory = 0;
    open = 0;
    return 0;
}

int VIObjFile::AbortOpen()
{
    open = 0;
    header.magic = 0;
    header.numObjects = 0;
    header.fileType = 0;
    header.first = 0;
    header.directory = -1;
    ((VIFile *)this)->Close();
    return 0;
}
