// Base::BlockAllocator: free lists of memory blocks by size; the list's number stands in front of the block.

#include "../ptrint.h"
extern "C" {
void __wrap_free(void *block);
}

namespace Base {

class BlockAllocator {
public:
    BlockAllocator();
    ~BlockAllocator();
    uptrint *getBlock(unsigned int size);
    void returnBlock(uptrint *block);

    uptrint *free[31];
};

BlockAllocator::BlockAllocator()
{
    for (unsigned int i = 0; i < 31; i++)
        free[i] = 0;
}

uptrint *BlockAllocator::getBlock(unsigned int size)
{
    unsigned int index = 16;
    unsigned int step = 16;
    while (step) {
        if (!(size >> index)) {
            step >>= 1;
            index -= step;
        } else if ((1u << index) < size) {
            step >>= 1;
            index += step;
        } else {
            break;
        }
    }
    index++;
    if (index < 2)
        index = 2;
    uptrint *block;
    if (!free[index]) {
        block = (uptrint *)calloc((1 << index) / 4 + 2, sizeof(uptrint));
        block[1] = index;
        block[0] = 0;
    } else {
        block = free[index];
        free[index] = (uptrint *)*block;
        *block = 0;
    }
    return block + 2;
}

BlockAllocator::~BlockAllocator()
{
    for (unsigned int i = 0; i < 31; i++) {
        while (free[i]) {
            uptrint *block = free[i];
            free[i] = (uptrint *)*block;
            __wrap_free(block);
        }
    }
}

void BlockAllocator::returnBlock(uptrint *block)
{
    if (block) {
        uptrint *start = block - 2;
        uptrint *index = block - 1;
        *start = (uptrint)free[*index];
        free[*index] = start;
    }
}

}
