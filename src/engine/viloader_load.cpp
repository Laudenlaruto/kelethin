// VILoader: asking for something, and going on with what was asked for.
#include "viloader.h"

class VIScene;

int VILoader::Load(int archive, unsigned int resource, unsigned long offset, unsigned int size, int zone)
{
    VILoaderTrans transfer;
    int index;
    if (archive < 0 || archive >= archiveCount)
        return -1;
    if (resource) {
        int entry = known.Find(resource);
        if (entry != known.End()) {
            index = known[entry];
            waiting[index].users++;
            return index;
        }
    }
    if (bufferSize + archives[archive].file.AsynchAlignment() * 2 < size)
        return -1;
    transfer.state = 0;
    transfer.users = 1;
    transfer.resource = resource;
    transfer.archive = archive;
    transfer.offset = offset;
    transfer.to = size;
    transfer.zone = zone;
    transfer.size = 0;
    Align(transfer);
    index = waiting.Add(transfer);
    if (index < 0)
        return -1;
    if (current == waiting.End())
        current = index;
    if (resource) {
        if (known.Insert(resource, index) < 0)
            return -1;
    }
    return index;
}

int VILoader::Process(VIScene &scene)
{
    int archive;
    if (current == waiting.End())
        return 0;
    if (waiting[current].state == 1) {
        archive = waiting[current].archive;
        if (archives[archive].file.IsAsynchComplete()) {
            waiting[current].state = 2;
            if (Complete(current, scene) < 0)
                return -1;
            current = waiting.Next(current);
            if (current == waiting.End())
                return 0;
        }
    }
    if (waiting[current].state == 0) {
        archive = waiting[current].archive;
        if (archives[archive].file.IsAsynchComplete()) {
            if (archives[archive].file.ReadAsynch(waiting[current].offset, buffer + waiting[current].wantedSize, waiting[current].alignedTo) < 0)
                return -1;
            waiting[current].state = 1;
        }
    }
    return 0;
}
