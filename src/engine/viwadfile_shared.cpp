// VIWadFile: reading the directory of the archive.
#include "vifile.h"
#include "viwadfile.h"

int VIWadFile::SharedInit()
{
    int magic;
    int version;
    int newCount;
    if (file.Read(&magic, sizeof(magic)) < 0)
        return -1;
    if (magic != *(const int *)"WADF")
        return -1;
    if (file.Read(&version, sizeof(version)) < 0)
        return -1;
    if (version >= 2)
        return -1;
    if (file.Read(&newCount, sizeof(newCount)) < 0)
        return -1;
    count = newCount;
    entries = new VIWadEntry[count];
    return file.Read(entries, count * sizeof(VIWadEntry)) < 0 ? -1 : 0;
}
