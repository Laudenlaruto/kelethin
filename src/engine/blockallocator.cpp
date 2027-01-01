// BlockAllocator: the pool of data blocks the connections share.
#include "tcpmanager.h"

extern "C" void *memset(void *to, int value, __SIZE_TYPE__ size);

data_block *BlockAllocator::getBlock()
{
    if (!head)
        realloc();
    data_block *block = head;
    head = block->next;
    count--;
    block->next = 0;
    return block;
}

// Keeps the block for later, unless there are enough already.
void BlockAllocator::returnBlock(data_block *block)
{
    block->used = 0;
    block->sent = 0;
    if (count >= limit) {
        if (block->data)
            delete[] block->data;
        delete block;
        return;
    }
    block->next = head;
    head = block;
    count++;
}

// As many blocks as the limit says, in front of those that are there.
void BlockAllocator::realloc()
{
    data_block *block = new data_block;
    data_block *first = block;
    count++;
    memset(block, 0, sizeof(data_block));
    block->data = new char[size];
    block->size = size;
    for (unsigned int i = 1; i < limit; i++) {
        block->next = new data_block;
        count++;
        block = block->next;
        memset(block, 0, sizeof(data_block));
        block->data = new char[size];
        block->size = size;
    }
    if (!head) {
        head = first;
        return;
    }
    block->next = head;
    head = first;
}
