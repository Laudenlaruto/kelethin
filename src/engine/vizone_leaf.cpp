// VIZone loading and per-leaf traversal.
#include "viloader.h"

int VIZone::Load(unsigned int id, int a, VILoader &loader, int b)
{
    unsigned long offset;
    unsigned int size;

    if (Find(id, offset, size))
        return loader.Load(b, id, offset, size, a);
    return -1;
}
