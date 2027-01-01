// Memory manager: fixed-size block pools (blockAlloc) and the general heap (memAlloc).
// Original translation unit: main/blockAllocInit.
#ifndef MEM_H
#define MEM_H

// One pool of equal-sized blocks. region[3] is a sentinel holding the end of the last pool
// (start) and the base of dataBlock (freeList).
struct BlockRegion {
    int blockSize;      // 0x00
    int count;          // 0x04
    char *start;        // 0x08
    void *freeList;     // 0x0C: singly linked through the first word of each free block
};

// Header of one heap block; the heap is a circular list starting at startNode.
struct MemNode {
    short magic;            // 0x00: 0xABCD
    unsigned short used;   // 0x02
    int size;               // 0x04
    char *tag;              // 0x08: allocation tag passed to memAlloc
    MemNode *next;          // 0x0C
    MemNode *prev;          // 0x10
    int marks;             // 0x14: one bit per memSetMark() group
    unsigned ra;            // 0x18: caller's return address (memAlloc)
    char data[1];           // 0x1C
};

#ifdef FAYDARK_PC
#define MEM_HEADER 0x28     // with 8-byte pointers
#else
#define MEM_HEADER 0x1C     // where data starts
#endif

inline int maxInt(int a, int b) { return a > b ? a : b; }

extern BlockRegion region[];
extern char dataBlock[];
extern MemNode *startNode;
extern int mark;
extern int MEM_FreeHeap;
extern int MEM_HeapCapacity;
extern int rawMin;
extern int MEM_DumpCount;
extern MemNode *movingNode;
void memCheckHeapReal(const char *file, int line);

void *memset(void *p, int c, __SIZE_TYPE__ n);
void *memcpy(void *d, const void *s, __SIZE_TYPE__ n);
void *memRealloc(void *p, int newSize);
void listSetCopyObject(void *p);

extern signed char enableMallocWrapper;
extern const char D_00483B10[];  // ""
void *memAlloc(int size, char *tag);


extern "C" {
char *strstr(const char *s, const char *sub);
int scePrintf(const char *fmt, ...);
void *malloc(__SIZE_TYPE__ size);
void free(void *p);
void *calloc(int n, int size);
__SIZE_TYPE__ strlen(const char *s);
char *strcpy(char *d, const char *s);
char *strdup(const char *s);
void *memalign(int align, int size);
void *realloc(void *p, int size);
void *__wrap_memalign(int align, int size);
void *__wrap_realloc(void *p, int size);
void *__wrap_malloc(unsigned size);
void __wrap_free(void *p);
void *__wrap_calloc(int n, int size);
char *__wrap_strdup(const char *s);
}

void blockAllocInit();
void *blockAlloc(int size);
int blockGetNmFree();
void blockFree(void *p);
void memSetMark(int group);
void memClearMark(int group);
void memFree(void *p);
void memInit(void *base, int size);
void memCheckHeapReal(const char *file, int line);
void memListNonLumpAllocations();
void memDumpHeap();
void dumpMem(void *p, int len);
void memScrunchHeap();
void memUnscrunchHeap();
void memScrambleFree();
void memDeleteMarked(int group);
int memBiggestFreeBlock();
int memTotalAllocations();

#endif
