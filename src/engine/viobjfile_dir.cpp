// VIObjFile: the start of a directory in an object file.
#include "viobjfile.h"

int VIObjFile::WriteDirBegin(unsigned short type, unsigned short version, unsigned long &position)
{
    if (WriteBegin(type, version, position) >= 0) {
        inDirectory = 1;
        header.directory = position;
        return 0;
    }
    return -1;
}
