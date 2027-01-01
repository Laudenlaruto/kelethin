// Resource system: .lmp lumps and disc (cd*) loading.
// Original translation unit: 0x001641A0-0x00166F98 (see config/SLUS_205.65.yaml).
#ifndef RESOURCE_H
#define RESOURCE_H

#include "../ptrint.h"

// --- .lmp file layout -------------------------------------------------------------

// Where the data of a member is: an offset in the lump, turned into an address by initLump. A lump may start anywhere: LUMP_START is what is added.
#ifndef FAYDARK_PC
typedef int LumpData;
#define LUMP_START(lump) ((int)(lump))
#else
struct LumpData : FilePointer<char> {
    template <class T> operator T *() const { return at ? (T *)(gameMemory + at) : 0; }
};
#define LUMP_START(lump) ((int)((char *)(lump) - gameMemory))
#endif

struct LumpEntry {
    FILE_POINTER(char) name;    // offset of the name on disk; turned into a pointer by lumpInitNames
    LumpData offset;            // member data, relative to the lump
    int size;
};

struct LumpHeader {
    unsigned short count;
    unsigned short pad;
    LumpEntry entries[1];
};

// --- runtime lump table -----------------------------------------------------------

// Who frees the data of a lump.
enum LumpOwner {
    LUMP_BORROWED,      // the caller of lumpAdd
    LUMP_ALLOCATED      // the lump system (memFree on unload)
};

struct Lump {
    char name[16];
    void *data;      // the lump; for a partial lump: resource name, data at +0x100
    int flags;       // bit 0: partial (a single resource loaded with lumpPartialLoad)
    int size;
    int soundSize;
    int lock;        // lumpClear(level) unloads lumps whose lock is <= level
    LumpOwner allocated;
};

// Disc directory of a DVD layer, read from the ISO9660 records of \\BG\\DATA.
struct DirEntry {
    char name[16];   // upper case, ";1"
    int lsn;
    int size;
    int pad[2];
};

struct directory {
    DirEntry entries[768];
    int count;
};

extern Lump lumps[];
extern int nmLumps;
extern int resourceFrame;
extern char discardable[];
extern directory *currentLayerDir;
extern directory layer0Dir;
extern directory layer1Dir;
extern int isDual;
extern unsigned int dualLayer2Start;

extern char cdBusy;
extern char streaming;
extern char streamPaused;
extern char *streamOutput;
extern int streamSizeLeft;
extern char *cdResult;        // status byte of the current request
extern char powerOffMode;

// Asynchronous lump load in flight (lumpLoadAsync); finished by cdProcess.
extern void *lumpLoadLump;
extern int lumpLoadSize;
extern char lumpLoadCompletionFlag;
extern char lumpLoadName[];

// Request handed to the IOP side by issueCommand().
struct CdCommand {
    int type;     // 1: read to EE memory, 2: read to IOP memory
    int lsn;      // first sector
    int sectors;
    ptrint dest;  // EE pointer or IOP address
};
extern CdCommand command;

struct sceCdlFILE {
    unsigned int lsn;
    unsigned int size;
    char name[16];
    unsigned char date[8];
    unsigned int flag;
};

struct sceCdRMode {
    unsigned char trycount;
    unsigned char spindlctrl;
    unsigned char datapattern;
    unsigned char pad;
};
extern sceCdRMode CDmode;

// Resource looked up by (lump, name), cached until the lump set changes.
class ResourceMap {
public:
    ResourceMap(char *lump, char *name);
    void *get();

    int frame;
    char *lump;
    char *name;
    void *data;
};

// --- C runtime / SCE --------------------------------------------------------------

extern "C" {
int strcmp(const char *, const char *);
char *strcpy(char *, const char *);
char *strrchr(const char *, int);
int sprintf(char *, const char *, ...);
void scePrintf(const char *, ...);  // <sceprint.h> declares it void
int sceCdStPause(void);
int sceCdStResume(void);
int sceCdStStop(void);
int sceCdStStart(unsigned int lbn, sceCdRMode *mode);
int sceCdStInit(unsigned int bufmax, unsigned int bankmax, uptrint iop_bufaddr);
int sceCdRead(unsigned int lbn, unsigned int sectors, void *buf, sceCdRMode *mode);
int sceCdReadIOPm(unsigned int lbn, unsigned int sectors, void *buf, sceCdRMode *mode);
int sceCdReadDvdDualInfo(int *on_dual, unsigned int *layer1_start);
struct sceCdlFILE;
int sceCdSearchFile(sceCdlFILE *fp, const char *name);
int sceCdLayerSearchFile(sceCdlFILE *fp, const char *name, int layer);
int sceCdSync(int mode);
int sceCdGetError(void);
int sceCdStRead(unsigned int sectors, unsigned int *buf, unsigned int mode, unsigned int *err);
void *sceSifAllocIopHeap(int size);
int strncmp(const char *, const char *, __SIZE_TYPE__);
__SIZE_TYPE__ strlen(const char *);
void *memcpy(void *, const void *, __SIZE_TYPE__);
void *memmove(void *, const void *, __SIZE_TYPE__);
void FlushCache(int);
extern const char _ctype_[];
}

// newlib <ctype.h> of the period
#define islower(c) ((_ctype_ + 1)[(unsigned)(c)] & 02)
#define toupper(c) ({ __typeof__(c) __x = (c); islower(__x) ? (__x - 'a' + 'A') : __x; })

// The game's assertion: write through a null pointer to stop in the debugger.
#define ASSERT(x) if (!(x)) *(int *)0 = 0

// --- other modules ----------------------------------------------------------------

struct _texture;
struct _worldHeader;
struct AnimationHeader;
struct Font;
struct _vagHeader;
void animInitAnimation(AnimationHeader *);
void animMapAnimationSounds(AnimationHeader *);
void memCheckHeapReal(const char *, int);
void modelInitModel(void *);
void textureInitTexture(_texture *);
void fontInitFont(Font *);
int worldInitWorld(_worldHeader *);
void soundAddSound(char *, _vagHeader *, bool);
void textAddText(void *);
extern bool noNewVags;
void textureFreeTexture(_texture *);
void worldFreeWorld(_worldHeader *);
void textRemoveText(void *);
void memFree(void *);
void *memRealloc(void *, int);
void *memAlloc(int, char *);
extern char engineCurrentLevelName[];
int soundGetFreeRam(void);

void soundLock(int);
void soundClear(int);
void enginePushBorderColor(unsigned int);
void enginePopBorderColor(void);
int engineSyncVBlank(void);

// --- this module ------------------------------------------------------------------

int initLump(void *lump);
int initFile(char *name, void *data, int size);
void lumpUnload(void *lump);
void *lumpQuery(char *name);
void *lumpFindResource(char *lump, char *name);
LumpEntry *lumpFind(void *lump, char *name);
void cdProcess(void);
void cdWait(void);
void issueCommand(void);
int cdDirectoryLookup(char *name, int *lsn, int *size, int);
void loadDirectory(directory *dir, int lsn, int sectors);
LumpHeader *lumpLoad(char *name);
void cdLoad(char *name, void *dest, int size, int offset);
void cdLoadAsync(char *name, void *dest, char *result, int size, int offset);
int cdIsBusy(void);

// Table of contents of a glob file (several lumps in one disc file, each
// padded to 0x800 bytes after the first sector).
struct GlobEntry {
    char name[36];
    int size;
};
extern GlobEntry globDir[52];

// lumpQuery's body; lumpLoad/lumpLoadAsync have it inlined. Neither an inline
// function nor a macro reproduces their code yet (see docs/progress-log.md).
inline void *lumpQueryInline(char *name)
{
    int i;
    for (i = 0; i < nmLumps; i++) {
        if (strcmp(lumps[i].name, name) == 0 && !(lumps[i].flags & 1))
            break;
    }
    if (i < nmLumps)
        return lumps[i].data;
    return 0;
}

// Round up to whole disc sectors.
inline int sectorAlign(int size)
{
    return (size + 0x7FF) & ~0x7FF;
}

// Bodies of lumpInitNames/lumpHeaderSize, inlined into lumpPartialLoad.
inline void lumpInitNamesInline(void *lump)
{
    LumpHeader *h = (LumpHeader *)lump;
    int i;
    LumpEntry *e = h->entries;
    for (i = 0; i < h->count; i++)
        FILE_RELOCATE(e[i].name, lump);
}

inline int lumpHeaderSizeInline(void *lump)
{
    LumpHeader *h = (LumpHeader *)lump;
    LumpEntry *last = &h->entries[h->count - 1];
    return FILE_OFFSET(last->name) + 0x80;
}

// Binary search over a lump's sorted entries (also inlined into lumpFindResource).
inline LumpEntry *lumpSearch(void *lump, char *name)
{
    LumpHeader *h = (LumpHeader *)lump;
    LumpEntry *e = h->entries;
    int lo = 0;
    int hi = h->count - 1;
    int last = hi;
    int mid, cmp;

    for (;;) {
        mid = (lo + hi) >> 1;
        if (mid < 0)
            cmp = 1;
        else if (mid > last)
            cmp = -1;
        else
            cmp = strcmp(name, e[mid].name);
        if (cmp == 0)
            return &e[mid];
        if (lo >= hi)
            return 0;
        if (cmp > 0)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
}

// The busy-wait every synchronous load ends with.
inline void cdSync(void)
{
    while (cdBusy) {
        cdProcess();
        engineSyncVBlank();
    }
}

// cdWait and cdLoadAsync, inlined into lumpLoadAsync.
extern const char D_004633F0[];  // "'%s' not found\n"
inline void cdWaitInline(void)
{
    enginePushBorderColor(0xFFFFFF);
    cdSync();
    enginePopBorderColor();
    if (streaming) {
        sceCdStPause();
        streaming = 0;
        streamPaused = 1;
    }
}

inline void cdLoadAsyncInline(char *name, void *dest, char *result, int size, int offset)
{
    int fsize;
    int lsn;

    cdWaitInline();
    if (!cdDirectoryLookup(name, &lsn, &fsize, 0)) {
        scePrintf(D_004633F0, name);
        *(int *)0 = 2;
        return;
    }
    if (!size)
        size = fsize;
    cdResult = result;
    *result = 0;
    command.type = 1;
    command.lsn = lsn + (offset >> 11);
    command.sectors = (size + 0x7FF) >> 11;
    command.dest = (ptrint)dest;
    issueCommand();
    cdBusy = 1;
}

// String literals still living in the disassembled data (migrated once the
// whole unit is decompiled).
extern const char D_004633F0[];  // "'%s' not found\n"
extern const char D_004634B0[] __attribute__((aligned(4)));  // "faydark1.lmp"
extern const char D_004634D0[] __attribute__((aligned(4)));  // "faydark2.lmp"

#endif
