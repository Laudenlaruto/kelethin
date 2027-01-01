// Memory for objects: the block allocator (mem.h) and placement new, as <new> declares it.
#ifndef NEW_H
#define NEW_H

void blockFree(void *p);
void *blockAlloc(int size);     // mem.h
// Placement new, as <new> declares it: objects are built in blocks from blockAlloc.
inline void *operator new(__SIZE_TYPE__ size, void *place) throw() { return place; }

#endif
