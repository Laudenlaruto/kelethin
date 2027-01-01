// The PS2's system: what the game needs of it so far.
#include "keep.h"
#include "platform.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <vector>

// ---------------------------------------------------------------- the memory for the game's own heap (memAlloc). Part of the program: see gameMemory in platform.cpp.
extern "C++" {
alignas(256) char gameHeap[128 << 20];
int gameHeapSize = sizeof gameHeap;
}

// ---------------------------------------------------------------- the memory of the PS2's second processor, for sound and file buffers. An address there is a number.
namespace {
char iop[2 << 20];
std::map<uintptr_t, uintptr_t> taken;       // start, size
}

extern "C" void *sceSifAllocIopHeap(int size)
{
    uintptr_t at = 0x1000, need = (uintptr_t(size) + 255) & ~uintptr_t(255);
    for (auto &[start, length] : taken) {
        if (start - at >= need)
            break;
        at = start + length;
    }
    if (size <= 0 || at + need > sizeof iop)
        return nullptr;
    taken[at] = need;
    return (void *)at;
}
extern "C" int sceSifFreeIopHeap(void *p) { return taken.erase((uintptr_t)p) ? 0 : -1; }
extern "C" int sceSifQueryTotalFreeMemSize()
{
    size_t used = 0x1000;
    for (auto &t : taken)
        used += t.second;
    return int(sizeof iop - used);
}
extern "C" int sceSifQueryMaxFreeMemSize()
{
    uintptr_t at = 0x1000, most = 0;
    for (auto &[start, length] : taken) {
        most = start - at > most ? start - at : most;
        at = start + length;
    }
    return int(sizeof iop - at > most ? sizeof iop - at : most);
}
char *iopMemory(uintptr_t address, size_t size) { return address < sizeof iop && size <= sizeof iop - address ? iop + address : nullptr; }

void keepSystem(bool keep)
{
    static std::vector<char> memory;
    static std::map<uintptr_t, uintptr_t> places;
    if (keep)
        memory.assign(iop, iop + sizeof iop), places = taken;
    else if (!memory.empty())
        std::copy(memory.begin(), memory.end(), iop), taken = places, memory = std::vector<char>();
}

extern "C" void FlushCache(int) {}
