// VIEESurfCache: which surface was used longest ago, and what is free.
#include "vicontainers.h"
#include "vimap.h"
#include "vieesurfcache.h"
#include "visurface.h"
#include "viraster_class.h"

int VIEESurfCache::AddToFreeMap(int block)
{
    if (blocks[block].freeEntry >= 0)
        return -1;
    unsigned int key = blocks[block].owner << 24 | blocks[block].size;
    int entry = freeMap.Insert(key, block);
    if (entry < 0)
        return -1;
    blocks[block].freeEntry = entry;
    return 0;
}

int VIEESurfCache::FindFree(VIEESurfAlloc &wanted)
{
    unsigned int key = wanted.bank << 24 | wanted.size;
    int entry = freeMap.LowerBound(key);
    if (entry != freeMap.End() && freeMap.Key(entry) >> 24 == wanted.bank) {
        wanted.block = freeMap[entry];
        return 1;
    }
    key = wanted.size | 0xFF000000;
    entry = freeMap.LowerBound(key);
    if (entry != freeMap.End()) {
        wanted.block = freeMap[entry];
        return 1;
    }
    return 0;
}

int VIEESurfCache::RemoveFromLRU(int entry)
{
    if (first == entry)
        first = entries[entry].next;
    else
        entries[entries[entry].previous].next = entries[entry].next;
    if (last != entry)
        entries[entries[entry].next].previous = entries[entry].previous;
    else
        last = entries[entry].previous;
    entries[entry].next = -1;
    entries[entry].previous = -1;
    return 0;
}

int VIEESurfCache::MoveToLRUEnd(int entry)
{
    if (last != entry) {
        if (first == -1) {
            entries[entry].next = -1;
            entries[entry].previous = -1;
            first = entry;
            last = entry;
        } else {
            if (first == entry) {
                entries[entries[entry].next].previous = -1;
                first = entries[entry].next;
            } else {
                if (entries[entry].previous != -1)
                    entries[entries[entry].previous].next = entries[entry].next;
                if (entries[entry].next != -1)
                    entries[entries[entry].next].previous = entries[entry].previous;
            }
            entries[last].next = entry;
            entries[entry].previous = last;
            entries[entry].next = -1;
            last = entry;
        }
    }
    return 0;
}

int VIEESurfCache::FindLRU(VIEESurfAlloc &wanted, VIRaster &raster)
{
    int found;
    while (!(found = FindFree(wanted))) {
        if (first == -1)
            return -1;
        if (entries[first].palette.size) {
            if (Deallocate(entries[first].palette) < 0)
                return -1;
        }
        if (Deallocate(entries[first].pixels) < 0)
            return -1;
        int entry = first;
        if (RemoveFromLRU(entry) < 0)
            return -1;
        raster.Surface(entries.Key(entry))->cached = -1;
        if (entries.Erase(entry) < 0)
            return -1;
    }
    return found;
}

int VIEESurfCache::Decache(VISurface &surface)
{
    if (surface.cached != -1) {
        int entry = surface.cached;
        if (entries[entry].palette.size) {
            if (Deallocate(entries[entry].palette) < 0)
                return -1;
        }
        if (Deallocate(entries[entry].pixels) < 0)
            return -1;
        if (RemoveFromLRU(entry) < 0)
            return -1;
        surface.cached = -1;
        if (entries.Erase(entry) < 0)
            return -1;
    }
    return 0;
}
