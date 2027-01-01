// Constructors of the block allocator and the surface class.
#include "tcpmanager.h"
#include "visurface.h"

BlockAllocator::BlockAllocator(unsigned int a, unsigned int b)
{
    head = 0;
    limit = b;
    size = a;
    count = 0;
    realloc();
}

VISurface::VISurface()
{
    width = 0;
    height = 0;
    index = -1;
    cached = -1;
    frame = 0;
    numLevels = 0;
    size = 0;
    data = 0;
    paletteTags = 0;
    store = VIPIXELS_32;
    locked = -1;
    changed = 1;
    for (int i = 9; i >= 0; i--)
        levels[i].tags = 0;
}
