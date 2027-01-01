// srs/VILoader: the archives and the buffer it reads into.
#include "../ptrint.h"
#include "viloader.h"

#ifndef FAYDARK_PC
void *operator new[](__SIZE_TYPE__ size) throw();
#endif

int VILoader::Clear()
{
    for (int i = 0; i < archiveCount; i++) {
        if (archives[i].file.Close() < 0)
            return -1;
    }
    if (archives) {
        delete[] archives;
        archiveCount = 0;
        archives = 0;
    }
    if (waiting.Clear() < 0)
        return -1;
    if (known.Clear() < 0)
        return -1;
    if (allocated) {
        delete[] allocated;
        buffer = 0;
        allocated = 0;
    }
    progress = 0;
    bufferSize = 0;
    current = -1;
    return 0;
}

int VILoader::Allocate()
{
    allocated = new char[bufferSize + 64];
    if (!allocated)
        return -1;
    buffer = (char *)((ptrint)(allocated + 64) & ~63);
    archives = new Archive[archiveCount];
    return archives ? 0 : -1;
}

int VILoader::OpenResourceFile(int archive, const char *name, VIScene &scene)
{
    VIESFParse parse;
    if (parse.ParseResourceFile(name, 1, scene, *(VIResourceDir *)&archives[archive].dir) < 0)
        return -1;
    if (archives[archive].file.Open(name, 97) < 0)
        return -1;
    return 0;
}

// Reads start and end at what the device can do.
int VILoader::Align(VILoaderTrans &transfer)
{
    Archive &archive = archives[transfer.archive];
    transfer.alignedTo = transfer.to;
    transfer.wantedSize = transfer.size;
    int unit = archive.file.AsynchAlignment();
    int extra = transfer.offset % unit;
    transfer.alignedTo += extra;
    transfer.offset -= (unsigned int)extra;
    transfer.size += extra;
    unsigned int rest = transfer.alignedTo % unit;
    if (rest)
        rest = unit - rest;
    transfer.alignedTo += rest;
    return 0;
}
