// VILoader: Init, and where a resource is.
#include "viloader.h"

int VILoader::Load(int archive, unsigned int id)
{
    unsigned long offset;
    unsigned int size;
    if (!Find(archive, id, offset, size))
        return -1;
    return Load(archive, id, offset, size);
}

int VILoader::Init(int newBuffer, int newArchives)
{
    if (Clear() < 0 || waiting.Init(100) < 0)
        return -1;
    current = waiting.End();
    archiveCount = newArchives;
    bufferSize = newBuffer;
    if (Allocate() < 0)
        return -1;
    parser.SetPermResource(0);
    return 0;
}

// The entries are in the order of their ids.
int VILoader::Find(int archive, unsigned int id, unsigned long &offset, unsigned int &size)
{
    VIArray<VIResourceElem> &entries = archives[archive].dir;
    int low = 0;
    int high = entries.size - 1;
    int middle;
    while (low <= high) {
        middle = (low + high) >> 1;
        if (entries[middle].id == id)
            break;
        VIResourceElem &entry = entries[middle];
        if (id < entry.id)
            high = middle - 1;
        else
            low = middle + 1;
    }
    if (low <= high) {
        offset = entries[middle].place;
        size = entries[middle].size;
        return 1;
    }
    return 0;
}
