// Memory manager (main/blockAllocInit).
#include "../ptrint.h"
#include "mem.h"

int blockGetNmFree()
{
    int total = 0;
    for (int i = 0; i < 3; i++) {
        int n = 0;
        for (void **p = (void **)region[i].freeList; p; p = (void **)*p)
            n++;
        total += n;
    }
    return total;
}

// Divides dataBlock into the blocks of the three pools and links the blocks of each into its free list.
void blockAllocInit()
{
    char *p = dataBlock;
#ifdef FAYDARK_PC
    // The objects have 8-byte pointers here: blocks twice as large, and port/data gives dataBlock twice the room.
    static int doubled[3];
    for (int i = 0; i < 3; i++)
        if (region[i].blockSize != doubled[i])
            doubled[i] = region[i].blockSize *= 2;
    memset(p, 0, 2 * 0xE7700);
#else
    memset(p, 0, 0xE7700);
#endif
    for (int i = 0; i < 3; i++) {
        region[i].start = p;
        p += region[i].blockSize * region[i].count;
        char *block = region[i].start;
        region[i].freeList = block;
        for (int j = 0; j < region[i].count - 1; j++) {
            char *next = block + region[i].blockSize;
            *(void **)block = next;
            block = next;
        }
        *(void **)block = 0;
    }
    region[3].start = p;
    region[3].freeList = dataBlock;
}

void *blockAlloc(int size)
{
    int i = 0;
    while (region[i].blockSize < size || !region[i].freeList)
        i++;
    if (i == 3)
        return 0;
    int blockSize = region[i].blockSize;
    char *block = (char *)region[i].freeList;
    region[i].freeList = *(void **)block;
    memset(block, 0, blockSize);
    listSetCopyObject(block);
    return block;
}

void blockFree(void *p)
{
    int i = 0;
    while ((char *)p >= region[i + 1].start)
        i++;
    void *head = region[i].freeList;
    region[i].freeList = p;
    *(void **)p = head;
}

void memSetMark(int group)
{
    mark |= 1 << group;
}

void memClearMark(int group)
{
    mark &= ~(1 << group);
}

#ifdef FAYDARK_PC
void hostLoads();                   // port/platform/host.cpp
#endif
void memInit(void *base, int size)
{
#ifdef FAYDARK_PC
    for (int i = 0; i < size; i += 0x800000) {      // four times as large here: the start screen goes on meanwhile
        memset((char *)base + i, 0xA5, size - i < 0x800000 ? size - i : 0x800000);
        hostLoads();
    }
#else
    for (int i = 0; i < size; i++)
        ((char *)base)[i] = 0xA5;
#endif
    MemNode *n = (MemNode *)base;
    movingNode = n;
    startNode = n;
    n->magic = (short)0xABCD;
    n->tag = 0;
    n->used = 0;
    n->size = size - MEM_HEADER;
    n->prev = n;
    n->next = n;
    MEM_FreeHeap = size - MEM_HEADER;
    MEM_HeapCapacity = size;
    rawMin = 0x24;
    MEM_DumpCount = 0;
}

// The address its caller returns to. (Retail copies the register, 0x144388; __builtin_return_address reads it back from the stack.)
static inline unsigned returnAddress()
{
    unsigned ra;
#ifdef FAYDARK_PC
    ra = 0;                    // PC64: the caller's address, which only the messages show
#else
    asm volatile("move %0,$31" : "=r"(ra));
#endif
    return ra;
}

// Takes `size` bytes from the heap: the first free block that is large enough. The data starts on a multiple of 256 (what lies before it stays a
// free block of its own), and what is left behind becomes one as well when it is more than rawMin. Dumps the heap and crashes when nothing fits.
void *memAlloc(int size, char *tag)
{
    unsigned ra = returnAddress();
    size = maxInt(size, 0x40);
    memCheckHeapReal("mem.cc", 0x1F6);
    MemNode *n = startNode;
    MemNode *first = n;
    int pad = -1;
    char *data;
    for (;;) {
        if (!n->used) {
            data = n->data;
            int need;
            int misaligned = (ptrint)n->data & 0xFF;
            if (misaligned) {
                pad = rawMin + MEM_HEADER;
                pad = pad - ((ptrint)n + pad) % 256 + 0x100;
                need = size + pad;
            } else {
                need = size;
            }
            need = (need + 7) & ~7;
            if (n->size >= need) {
                if (misaligned) {
                    int front = pad - 2 * MEM_HEADER;
                    MemNode *np = (MemNode *)((char *)n + front + MEM_HEADER);
                    np->next = n->next;
                    np->prev = n;
                    np->size = n->size - front - MEM_HEADER;
                    n->next->prev = np;
                    n->next = np;
                    n->size = front;
                    data = np->data;
                    np->magic = (short)0xABCD;
                    np->used = 0;
                    np->tag = 0;
                    n = np;
                }
                if (n->size - need > rawMin) {
                    MemNode *rest = (MemNode *)((char *)n + need + MEM_HEADER);
                    rest->next = n->next;
                    rest->prev = n;
                    rest->size = n->size - need - MEM_HEADER;
                    n->next->prev = rest;
                    rest->magic = (short)0xABCD;
                    rest->used = 0;
                    rest->tag = 0;
                    n->next = rest;
                    n->size = need;
                }
                MEM_FreeHeap -= n->size + MEM_HEADER;
                n->tag = tag;
                n->used = 1;
                n->marks = mark;
                goto found;
            }
        }
        n = n->next;
        if (n == first) {
            memDumpHeap();
            scePrintf("memAlloc failed!  (ra=%x, size=%d)\n", ra, size);
            *(int *)0 = 0;
            return 0;
        }
    }
found:
    movingNode = n->next;
    n->ra = ra;
    return data;
}

// Makes a block smaller in place (when that frees more than 128 bytes) or moves it to a larger one.
void *memRealloc(void *p, int newSize)
{
    MemNode *n = (MemNode *)((char *)p - MEM_HEADER);
    newSize = maxInt(newSize, 0x40);
    int size = n->size;
    if (size < newSize) {
        void *q = memAlloc(newSize, (char *)D_00483B10);
        memcpy(q, p, n->size);
        return q;
    }
    if (size - newSize > 0x80) {
        newSize = (newSize + 7) & ~7;
        MemNode *rest = (MemNode *)((char *)n + newSize + MEM_HEADER);
        rest->next = n->next;
        rest->prev = n;
        rest->size = size - newSize - MEM_HEADER;
        n->next->prev = rest;
        rest->magic = (short)0xABCD;
        rest->used = 1;
        rest->tag = 0;
        n->next = rest;
        n->size = newSize;
        memFree((char *)p + newSize + MEM_HEADER);
    }
    return p;
}

void memCheckHeapReal(const char *, int)
{
}

void memDumpHeap()
{
    scePrintf("---------------------------------------\n");
    scePrintf("     Start Heap Dump (%d)\n", MEM_DumpCount);
    MemNode *n = startNode;
    do {
        char *data = n->data;
        if (!n->used)
            scePrintf("Free at %x, %d bytes.\n", data, n->size);
        else
            scePrintf("Used at %x '%s' (ra=%x), %d bytes.\n", data, n->tag, n->ra, n->size);
        n = n->next;
    } while (n != startNode);
    scePrintf("Total=%d, Used=%d, Free=%d\n", MEM_HeapCapacity, MEM_HeapCapacity - MEM_FreeHeap, MEM_FreeHeap);
    scePrintf("      End Heap Dump (%d) \n", MEM_DumpCount++);
    scePrintf("---------------------------------------\n");
}

void dumpMem(void *p, int len)
{
    char *a = (char *)((uptrint)p & ~0xF);
    char *end = (char *)p + len;
    for (; a < end; a++) {
    }
}

void memListNonLumpAllocations()
{
    MemNode *n = startNode;
    MemNode *first = n;
    do {
        if (n->used) {
            if (!strstr(n->tag, ".lmp"))
                scePrintf("%s: \t%dk\n", n->tag, n->size >> 10);
            first = startNode;
        }
        n = n->next;
    } while (n != first);
}

void memScrunchHeap()
{
#ifndef FAYDARK_PC              // PC64: cuts the heap off at 27 MB, which is an address of the PS2
    __wrap_realloc(startNode, 0x1B00000 - (ptrint)startNode);
#endif
}

void memUnscrunchHeap()
{
    __wrap_realloc(startNode, MEM_HeapCapacity);
}

void *__wrap_memalign(int align, int size)
{
    if (!enableMallocWrapper)
        return memalign(align, size);
    return memAlloc(size, "fake malloc");
}

void *__wrap_realloc(void *p, int size)
{
    if (!enableMallocWrapper)
        return realloc(p, size);
    return memRealloc(p, size);
}

void *__wrap_malloc(unsigned size)
{
    if (!enableMallocWrapper)
        return malloc(size);
    return memAlloc(size, "fake malloc");
}

void __wrap_free(void *p)
{
    if (!enableMallocWrapper)
        return free(p);
    return memFree(p);
}

void *__wrap_calloc(int n, int size)
{
    if (!enableMallocWrapper)
        return calloc(n, size);
    int total = n * size;
    void *p = memAlloc(total, (char *)D_00483B10);
    memset(p, 0, total);
    return p;
}

char *__wrap_strdup(const char *s)
{
    if (!enableMallocWrapper)
        return strdup(s);
    char *p = (char *)memAlloc(strlen(s) + 1, (char *)D_00483B10);
    strcpy(p, s);
    return p;
}

void memScrambleFree()
{
    MemNode *n = startNode;
    MemNode *first = n;
    do {
        if (!n->used) {
            memset(n->data, 0xA5, n->size);
            first = startNode;
        }
        n = n->next;
    } while (n != first);
}

// Gives a block back to the heap, joined with the next and the previous one when they are free.
void memFree(void *p)
{
    memCheckHeapReal("mem.cc", 0x247);
    MemNode *n = (MemNode *)p;
    n = (MemNode *)((char *)n - MEM_HEADER);
    int size = n->size;
    MemNode *next = n->next;
    MEM_FreeHeap += size + MEM_HEADER;
    movingNode = n;
    n->used = 0;
    n->tag = 0;
    if (!next->used && n < next) {
        next->next->prev = n;
        next->used = 2;
        n->size = size + next->size + MEM_HEADER;
        n->next = n->next->next;
    }
    MemNode *prev = n->prev;
    if (!prev->used && prev < n) {
        n->used = 2;
        prev->size = prev->size + n->size + MEM_HEADER;
        prev->next = n->next;
        n->next->prev = n->prev;
        movingNode = n->prev;
    }
}

void memDeleteMarked(int group)
{
    for (;;) {
        int done = 1;
        MemNode *n = startNode;
        MemNode *first = n;
        do {
            char *data = n->data;
            if (n->used) {
                if ((n->marks >> group) & 1) {
                    memFree(data);
                    done = 0;
                    break;
                }
            }
            n = n->next;
        } while (n != first);
        if (done)
            break;
    }
}

int memTotalAllocations()
{
    int total = 0;
    MemNode *n = startNode;
    do {
        if (n->used)
            total += n->size;
        n = n->next;
    } while (n != startNode);
    return total;
}

int memBiggestFreeBlock()
{
    int best = 0;
    MemNode *n = startNode;
    do {
        if (!n->used && best < n->size)
            best = n->size;
        n = n->next;
    } while (n != startNode);
    return best;
}
