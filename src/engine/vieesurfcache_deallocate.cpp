// VIEESurfCache::Deallocate: gives a block back, and joins it with the free ones beside it.
#include "vicontainers.h"
#include "vimap.h"
#include "vieesurfcache.h"

#define PAGE 0x2000             // the size of a page of the surface memory
#define NOBODY 0xFF             // owner of the pages that are free for any size

struct VIEESurfCacheInfo;

#define RoundUp(value, unit) (((value) & ((unit) - 1)) ? (value) - ((value) & ((unit) - 1)) + (unit) : (value))
inline int VIEESurfCache::RemoveFromFreeMap(int block)
{
    int entry = blocks[block].freeEntry;
    if (entry < 0)
        return -1;
    if (freeMap.Erase(entry) < 0)
        return -1;
    blocks[block].freeEntry = -1;
    return 0;
}

int VIEESurfCache::Deallocate(VIEESurfAlloc &allocation)
{
    int block = allocation.block;
    int next;
    int page;
    int added;
    VIEEBucket rest;
    if (block != blocks.Begin()) {
        next = blocks.Prev(block);
        if (blocks[next].freeEntry != -1 && blocks[next].owner == blocks[block].owner) {
            if (RemoveFromFreeMap(next) < 0)
                return -1;
            blocks[next].size += blocks[block].size;
            if (blocks.Erase(block) < 0)
                return -1;
            block = next;
        }
    }
    next = blocks.Next(block);
    if (next != blocks.End() && blocks[next].freeEntry != -1 && blocks[next].owner == blocks[block].owner) {
        if (RemoveFromFreeMap(next) < 0)
            return -1;
        blocks[block].size += blocks[next].size;
        if (blocks.Erase(next) < 0)
            return -1;
    }
    if ((blocks[block].address & -PAGE) != blocks[block].address) {
        page = RoundUp(blocks[block].address, PAGE);
        if (page < blocks[block].address + blocks[block].size) {
            rest.size = blocks[block].address + blocks[block].size - page;
            rest.address = page;
            rest.owner = allocation.bank;
            rest.freeEntry = -1;
            blocks[block].size -= rest.size;
            added = blocks.Insert(rest, blocks.Next(block));
            if (added < 0)
                return -1;
            if (AddToFreeMap(block) < 0)
                return -1;
            block = added;
        }
    }
    if ((blocks[block].address & -PAGE) == blocks[block].address) {
        if (blocks[block].size >= PAGE) {
            int size = blocks[block].size;
            if (RoundUp(size, PAGE) != size) {
                int end = blocks[block].address + blocks[block].size;
                page = end & -PAGE;
                rest.address = page;
                rest.size = end - page;
                rest.owner = allocation.bank;
                rest.freeEntry = -1;
                blocks[block].owner = NOBODY;
                blocks[block].size -= rest.size;
                added = blocks.Insert(rest, blocks.Next(block));
                if (added < 0)
                    return -1;
                if (AddToFreeMap(added) < 0)
                    return -1;
            }
            blocks[block].owner = NOBODY;
        }
        if (blocks[block].owner == NOBODY) {
            if (block != blocks.Begin()) {
                next = blocks.Prev(block);
                if (blocks[next].freeEntry != -1 && blocks[next].owner == blocks[block].owner) {
                    if (RemoveFromFreeMap(next) < 0)
                        return -1;
                    blocks[next].size += blocks[block].size;
                    if (blocks.Erase(block) < 0)
                        return -1;
                    block = next;
                }
            }
            next = blocks.Next(block);
            if (next != blocks.End() && blocks[next].freeEntry != -1 && blocks[next].owner == blocks[block].owner) {
                if (RemoveFromFreeMap(next) < 0)
                    return -1;
                blocks[block].size += blocks[next].size;
                if (blocks.Erase(next) < 0)
                    return -1;
            }
        }
    }
    if (AddToFreeMap(block) < 0)
        return -1;
    used -= allocation.size;
    return 0;
}
