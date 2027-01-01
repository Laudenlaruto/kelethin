#include "../ptrint.h"
#include "resource.h"

void lumpRename(char *from, char *to)
{
    int i;
    for (i = 0; i < nmLumps; i++) {
        if (strcmp(lumps[i].name, from) == 0)
            strcpy(lumps[i].name, to);
    }
}

void lumpLock(int level)
{
    int i;
    for (i = 0; i < nmLumps; i++) {
        if (lumps[i].lock < level)
            lumps[i].lock = level;
    }
    soundLock(level);
}

void lumpSetDiscardable(char *name)
{
    if (strcmp(name, discardable) == 0)
        return;
    if (discardable[0]) {
        lumpUnload(lumpQuery(discardable));
        discardable[0] = 0;
    }
    strcpy(discardable, name);
}

void lumpCheck(void)
{
    int i;
    for (i = 0; i < nmLumps; i++)
        ;
}

void lumpClear(int level)
{
    discardable[0] = 0;
    soundClear(level);
    while (nmLumps > 0 && lumps[nmLumps - 1].lock <= level)
        lumpUnload(lumps[nmLumps - 1].data);
    resourceFrame++;
}

int lumpAdd(void *data, const char *name)
{
    int r;
    Lump *l;

    ASSERT(data);
    r = initLump(data);
    l = &lumps[nmLumps++];
    strcpy(l->name, name);
    l->flags = 0;
    l->data = data;
    l->size = 0;
    l->soundSize = 0;
    l->lock = 0;
    l->allocated = LUMP_BORROWED;
    return r;
}

void lumpInitNames(void *lump)
{
    LumpHeader *h = (LumpHeader *)lump;
    int i;
    LumpEntry *e = h->entries;
    for (i = 0; i < h->count; i++)
        FILE_RELOCATE(e[i].name, lump);
}

LumpEntry *lumpFind(void *lump, char *name)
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

LumpEntry *lumpFindByType(void *lump, char *type, int n)
{
    LumpHeader *h = (LumpHeader *)lump;
    LumpEntry *base = h->entries;
    LumpEntry *e = base;
    int count = h->count;
    int i;
    char *dot;

    for (i = 0; i < count; i++) {
        dot = strrchr((e++)->name, '.');
        if (dot && strcmp(type, dot + 1) == 0) {
            if (--n == -1)
                break;
        }
    }
    if (i == count)
        return 0;
    return &base[i];
}

int cdCheckForFileInCurrentLayer(char *name)
{
    char buf[80];
    char *p;
    int i;

    sprintf(buf, "%s;1", name);
    for (p = buf; *p; p++)
        *p = toupper(*p);
    for (i = 0; i < currentLayerDir->count; i++) {
        if (strcmp(buf, currentLayerDir->entries[i].name) == 0)
            break;
    }
    return i != currentLayerDir->count;
}

void cdStartStream(char *name, int offset)
{
    int size;
    int lsn;

    streamOutput = 0;
    streamSizeLeft = 0;
    if (!cdDirectoryLookup(name, &lsn, &size, 0)) {
        scePrintf("'%s' not found\n", name);
        return;
    }
    streaming = 1;
    enginePushBorderColor(0xFFFFFF);
    while (!sceCdStStart(lsn + (offset >> 11), &CDmode)) {
        engineSyncVBlank();
        if (powerOffMode)
            for (;;)
                ;
    }
    enginePopBorderColor();
}

void cdStreamLoadAsync(char *buf, char *result, int size)
{
    if (streamPaused) {
        sceCdStResume();
        streaming = 1;
        streamPaused = 0;
    }
    cdResult = result;
    *result = 0;
    streamOutput = buf;
    streamSizeLeft = size;
    cdBusy = 1;
}

void cdStreamLoad(char *buf, int size)
{
    char result;

    if (streamPaused) {
        sceCdStResume();
        streaming = 1;
        streamPaused = 0;
    }
    cdBusy = 1;
    streamOutput = buf;
    streamSizeLeft = size;
    cdResult = &result;
    result = 0;
    enginePushBorderColor(0xFFFFFF);
    cdSync();
    enginePopBorderColor();
}

void cdEndStream(void)
{
    if (streamPaused) {
        sceCdStResume();
        streaming = 1;
        streamPaused = 0;
    }
    sceCdStStop();
    streaming = 0;
    streamOutput = 0;
    streamSizeLeft = 0;
}

void cdLoadAsyncIOP(char *name, int iopAddr, char *result, int size, int offset)
{
    int fsize;
    int lsn;

    if (!cdDirectoryLookup(name, &lsn, &fsize, 0)) {
        scePrintf("'%s' not found\n", name);
        ASSERT(0);
        return;
    }
    if (!size)
        size = fsize;
    cdResult = result;
    *result = 0;
    command.dest = iopAddr;
    command.lsn = lsn + (offset >> 11);
    command.sectors = (size + 0x7FF) >> 11;
    command.type = 2;
    issueCommand();
    cdBusy = 1;
}

void cdLoadIOP(char *name, int iopAddr, int size, int offset)
{
    char result;
    int fsize;
    int lsn;

    if (!cdDirectoryLookup(name, &lsn, &fsize, 0)) {
        scePrintf("'%s' not found\n", name);
        ASSERT(0);
    } else {
        if (!size)
            size = fsize;
        command.type = 2;
        command.lsn = lsn + (offset >> 11);
        command.sectors = (size + 0x7FF) >> 11;
        command.dest = iopAddr;
        cdResult = &result;
        *cdResult = 0;
        issueCommand();
        cdBusy = 1;
    }
    enginePushBorderColor(0xFFFFFF);
    cdSync();
    enginePopBorderColor();
}

void cdLoadAsync(char *name, void *dest, char *result, int size, int offset)
{
    int fsize;
    int lsn;

    cdWait();
    if (!cdDirectoryLookup(name, &lsn, &fsize, 0)) {
        scePrintf("'%s' not found\n", name);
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

void cdClear(void)
{
    cdWait();
    if (streaming || streamPaused)
        sceCdStStop();
    streamPaused = 0;
    cdBusy = 0;
    streaming = 0;
}

int cdIsBusy(void)
{
    return cdBusy || streaming;
}

int cdIsBusyStreamingNonwithstanding(void)
{
    return cdBusy;
}

// Initialise one member of a freshly loaded lump according to its extension.
// Returns how many bytes of the member can be given back to the heap.
int initFile(char *name, void *data, int size)
{
    int unused = 0;
    char *dot = strrchr(name, '.');
    char *ext;

    if (!dot)
        return 0;
    ext = dot + 1;
    if (strcmp(ext, "anm") == 0) {
        animInitAnimation((AnimationHeader *)data);
    } else if (strcmp(ext, "vif") == 0) {
        modelInitModel(data);
    } else if (strcmp(ext, "tex") == 0) {
        textureInitTexture((_texture *)data);
    } else if (strcmp(ext, "fnt") == 0) {
        fontInitFont((Font *)data);
    } else if (strcmp(ext, "world") == 0) {
        int used = worldInitWorld((_worldHeader *)data);
        if (used)
            unused = size - used;
    } else if (strcmp(ext, "vag") == 0) {
        unused = size - 0x40;
        soundAddSound(name, (_vagHeader *)data, noNewVags);
    } else if (strcmp(ext, "uni") == 0) {
        textAddText(data);
    } else if (strcmp(ext, "etex") == 0) {
    }
    return unused;
}

// Takes a prefix off a name (in place). Returns whether the name had it.
static int stripPrefix(char *name, const char *prefix, int len)
{
    if (strncmp(name, prefix, len) != 0)
        return 0;
    char *rest = name + len;
    memmove(name, rest, strlen(name) - (len - 1));
    return 1;
}

// Relocate a freshly loaded lump and initialise its members. Member data is compacted down over the bytes initFile gives back, "ntsc_"
// prefixes are stripped and unshared "pal_" members dropped. Returns the bytes freed.
int initLump(void *lump)
{
    LumpHeader *h = (LumpHeader *)lump;
    LumpEntry *entries = h->entries;
    int n = h->count;
    int freed;
    unsigned int last;
    int i, j;

    i = 0;
    memCheckHeapReal("lump.cc", 0x12A);
    last = 0;
    freed = 0;
    for (; i < n; i++) {
        FILE_RELOCATE(entries[i].offset, lump);
        FILE_RELOCATE(entries[i].name, lump);
        if (last < (unsigned int)FILE_OFFSET(entries[i].offset)) {
            int refs;
            int size = entries[i].size;

            if (!size) {
                scePrintf("!!!!!!!!!! %s is fucked\n", (char *)entries[i].name);
                ASSERT(size);
            }
            last = FILE_OFFSET(entries[i].offset);
            if (freed > 0) {
                for (int j = i + 1; j < n; j++) {
                    if (FILE_OFFSET(entries[j].offset) + LUMP_START(lump) == FILE_OFFSET(entries[i].offset))
#ifdef FAYDARK_PC
                        entries[j].offset.at -= freed;
                }
                entries[i].offset.at -= freed;
                memcpy((void *)entries[i].offset, gameMemory + last, entries[i].size);
#else
                        entries[j].offset -= freed;
                }
                entries[i].offset -= freed;
                memcpy((void *)entries[i].offset, (void *)last, entries[i].size);
#endif
            }

            stripPrefix((char *)entries[i].name, "ntsc_", 5);
            char pal = stripPrefix((char *)entries[i].name, "pal_", 4);

            refs = 0;
            for (int j = 0; j < i; j++) {
                if (FILE_OFFSET(entries[i].offset) == FILE_OFFSET(entries[j].offset))
                    refs++;
            }
            for (int j = i + 1; j < n; j++) {
                if (FILE_OFFSET(entries[i].offset) == FILE_OFFSET(entries[j].offset) + LUMP_START(lump))
                    refs++;
            }
            if (refs > 0)
                pal = 0;

            if (pal) {
                freed += entries[i].size;
                freed &= ~0x7F;
                for (int k = i; k < n; k++)
                    entries[k] = entries[k + 1];
                i--;
                n--;
                h->count--;
            } else {
                freed += initFile(entries[i].name, (void *)entries[i].offset, entries[i].size);
                freed &= ~0x7F;
            }
        }
    }

    for (i = 0; i < n; i++) {
        char *dot = strrchr(entries[i].name, '.');
        if (dot && strcmp(dot + 1, "anm") == 0)
            animMapAnimationSounds((AnimationHeader *)entries[i].offset);
    }
    memCheckHeapReal("lump.cc", 0x190);
    return freed;
}

void freeLump(void *lump)
{
    LumpHeader *h = (LumpHeader *)lump;
    LumpEntry *e;
    int n, i;
    char *dot, *ext;
    void *data;

    if (!lump)
        return;
    n = h->count;
    e = h->entries;
    for (i = 0; i < n; i++) {
        data = (void *)e[i].offset;
        dot = strrchr(e[i].name, '.');
        if (dot) {
            ext = dot + 1;
            if (strcmp(ext, "tex") == 0)
                textureFreeTexture((_texture *)data);
            else if (strcmp(ext, "world") == 0)
                worldFreeWorld((_worldHeader *)data);
            else if (strcmp(ext, "uni") == 0)
                textRemoveText(data);
        }
    }
}

void lumpUnload(void *data)
{
    int i;

    for (i = 0; i < nmLumps; i++) {
        if (lumps[i].data == data)
            break;
    }
    if (i == nmLumps)
        return;
    if (lumps[i].flags & 1) {
        char *dot = strrchr((char *)data, '.');
        void *res = (char *)data + 0x100;
        if (dot) {
            char *ext = dot + 1;
            if (strcmp(ext, "tex") == 0)
                textureFreeTexture((_texture *)res);
            else if (strcmp(ext, "world") == 0)
                worldFreeWorld((_worldHeader *)res);
            else if (strcmp(ext, "uni") == 0)
                textRemoveText(res);
        }
    } else {
        freeLump(data);
    }
    if (lumps[i].allocated)
        memFree(data);
    for (int j = i; j < nmLumps - 1; j++)
        lumps[j] = lumps[j + 1];
    nmLumps--;
}

// The entry address is written lo * 12 + base: retail adds the offset first.
LumpEntry *lumpFindByPrefix(void *lump, char *prefix)
{
    LumpHeader *h = (LumpHeader *)lump;
    LumpEntry *base = h->entries;
    LumpEntry *e;
    int count = h->count;
    int lo = 0;
    int hi = count - 1;
    int last = hi;
    int mid, cmp;

    for (;;) {
        mid = (lo + hi) >> 1;
        if (mid < 0)
            cmp = 1;
        else if (mid > last)
            cmp = -1;
        else
            cmp = strcmp(prefix, base[mid].name);
        if (lo >= hi) {
            if (strncmp(prefix, (e = (LumpEntry *)(lo * 12 + (ptrint)base))->name, strlen(prefix)) == 0)
                return e;
            if (lo + 1 < count) {
                if (strncmp(prefix, (++e)->name, strlen(prefix)) == 0)
                    return e;
            }
            return 0;
        }
        if (cmp > 0)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
}

void issueCommand(void)
{
    switch (command.type) {
    case 2:
        enginePushBorderColor(0xFFFFFF);
        while (!sceCdReadIOPm(command.lsn, command.sectors, (void *)command.dest, &CDmode)) {
            engineSyncVBlank();
            if (powerOffMode)
                for (;;)
                    ;
        }
        enginePopBorderColor();
        break;
    case 1:
        enginePushBorderColor(0xFFFFFF);
        while (!sceCdRead(command.lsn, command.sectors, (void *)command.dest, &CDmode)) {
            engineSyncVBlank();
            if (powerOffMode)
                for (;;)
                    ;
        }
        enginePopBorderColor();
        break;
    }
}

// Reads an ISO9660 directory extent: for each record, the name (length at +0x20), the little-endian start sector
// (+2) and size (+10). The last-character index is computed once per record (not re-read in the loop test).
void loadDirectory(directory *dir, int lsn, int sectors)
{
    unsigned char raw[0x900];
    char name[64];
    unsigned char *buf = (unsigned char *)(((ptrint)raw + 0xFF) & ~0xFF);
    int s;

    dir->count = 0;
    for (s = 0; s < sectors; s++) {
        int off = 0;
        sceCdRead(lsn + s, 1, buf, &CDmode);
        sceCdSync(0);
        while (buf[off] != 0) {
            int j, k = 0;
            int end = off + buf[off + 0x20] + 0x20;
            int start, size;
            int o2, o10;
            for (j = off + 0x21; j <= end; j++)
                name[k++] = buf[j];
            name[k] = 0;
            o2 = off + 2;
            o10 = off + 10;
            start = buf[o2] + (buf[o2 + 1] << 8) + (buf[o2 + 2] << 16) + (buf[o2 + 3] << 24);
            size = buf[o10] + (buf[o10 + 1] << 8) + (buf[o10 + 2] << 16) + (buf[o10 + 3] << 24);
            strcpy(dir->entries[dir->count].name, name);
            dir->entries[dir->count].lsn = start;
            dir->entries[dir->count].size = size;
            dir->count++;
            off += buf[off];
        }
    }
}

void cdInit(void)
{
    sceCdlFILE file;

    CDmode.trycount = 200;
    CDmode.spindlctrl = 0;
    CDmode.datapattern = 0;
    sceCdReadDvdDualInfo(&isDual, &dualLayer2Start);
    if (isDual)
        CDmode.spindlctrl = 0;
    if (sceCdSearchFile(&file, "\\BG\\DATA"))
        loadDirectory(&layer0Dir, file.lsn, (file.size + 0x7FF) >> 11);
    // PC64: the stream buffer is in the IOP's memory
    sceCdStInit(0x28, 3, ((uptrint)sceSifAllocIopHeap(0x14800) + 0x7FF) & ~0x7FF);
}

// Finds a file of \\BG\\DATA: in the directory of the layer in use, then on a dual layer disc in the other one's, which becomes the one in use when it
// has the file. (Both ways of the test at 0x1650a4 store the same speed; retail keeps the address that was compared.)
int cdDirectoryLookup(char *name, int *lsn, int *size, int)
{
    char buf[80];
    sceCdlFILE file1;
    sceCdlFILE file0;
    directory *other;
    char *p;
    int i;

    sprintf(buf, "%s;1", name);
    for (p = buf; *p; p++)
        *p = toupper(*p);
    for (i = 0; i < currentLayerDir->count; i++) {
        if (strcmp(buf, currentLayerDir->entries[i].name) == 0)
            break;
    }
    if (isDual && i == currentLayerDir->count) {
        if (currentLayerDir == &layer0Dir) {
            cdWait();
            int found = sceCdLayerSearchFile(&file1, "\\BG\\DATA", 1);
            if (layer1Dir.count == 0 && found)
                loadDirectory(&layer1Dir, file1.lsn, (file1.size + 0x7FF) >> 11);
            other = &layer1Dir;
        } else {
            cdWait();
            sceCdLayerSearchFile(&file0, "\\BG\\DATA", 0);
            other = &layer0Dir;
        }
        for (i = 0; i < other->count; i++) {
            if (strcmp(buf, other->entries[i].name) == 0)
                break;
        }
        if (i < other->count) {
            currentLayerDir = other;
            if (currentLayerDir == &layer0Dir)
                CDmode.spindlctrl = 0;
            else
                CDmode.spindlctrl = 0;
        }
    }
    if (i == currentLayerDir->count)
        return 0;
    if (lsn) {
        int where = currentLayerDir->entries[i].lsn;
        if (currentLayerDir == &layer1Dir)
            where += dualLayer2Start;
        *lsn = where;
    }
    if (size)
        *size = currentLayerDir->entries[i].size;
    return 1;
}

void cdLoad(char *name, void *dest, int size, int offset)
{
    char result;
    cdLoadAsync(name, dest, &result, size, offset);
    enginePushBorderColor(0xFFFFFF);
    cdSync();
    enginePopBorderColor();
}

void cdWait(void)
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

void lumpSitrepMemReport(void)
{
    int i;
    for (i = 0; i < nmLumps; i++)
        scePrintf("sitlmpmem: %s\n", lumps[i].name);
}

void lumpUnusedReport(void)
{
}

void *lumpQuery(char *name)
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

// Size of the header + name table: the last name's offset plus slack.
int lumpHeaderSize(void *lump)
{
    LumpHeader *h = (LumpHeader *)lump;
    LumpEntry *last = &h->entries[h->count - 1];
    return FILE_OFFSET(last->name) + 0x80;
}

ResourceMap::ResourceMap(char *lump, char *name)
{
    frame = -1;
    this->name = name;
    this->lump = lump;
}

void *ResourceMap::get()
{
    if (frame != resourceFrame) {
        data = lumpFindResource(lump, name);
        frame = resourceFrame;
    }
    return data;
}

// Called every frame: advances the current disc request or stream, and
// registers an asynchronously loaded lump once its data has arrived.
void cdProcess(void)
{
    char busy = cdBusy;
    void *lump;
    unsigned int err;
    int read;

    if (busy == 1) {
        if (!streaming) {
            if (sceCdSync(1) == 0) {
                if (sceCdGetError())
                    issueCommand();
                else {
                    *cdResult = busy;
                    cdBusy = 0;
                }
            }
        } else if (streamSizeLeft > 0) {
            err = 0;
            read = sceCdStRead(streamSizeLeft >> 11, (unsigned int *)streamOutput, 0, &err) << 11;
            streamSizeLeft -= read;
            streamOutput += read;
            if (streamSizeLeft == 0) {
                *cdResult = busy;
                cdBusy = 0;
            }
        }
    }
    lump = lumpLoadLump;
    if (lump && lumpLoadCompletionFlag) {
        int size = lumpLoadSize;
        int soundFree = soundGetFreeRam();
        char *name = lumpLoadName;
        size = size - initLump(lump);
        size = size + 0x100;
        memRealloc(lump, size);
        lumps[nmLumps].size = size;
        lumps[nmLumps].soundSize = soundFree - soundGetFreeRam();
        lumps[nmLumps].flags = 0;
        lumps[nmLumps].lock = 0;
        strcpy(lumps[nmLumps].name, name);
        lumpLoadLump = 0;
        lumps[nmLumps].data = lump;
        lumps[nmLumps].allocated = LUMP_ALLOCATED;
        nmLumps++;
        lumpLoadCompletionFlag = 0;
    }
}

int lumpMemoryReport(void)
{
    int i;
    int total = 0;

    for (i = 0; i < nmLumps; i++) {
        if (lumps[i].flags & 1)
            scePrintf("%s: \t%dk (partial:%s) ", lumps[i].name, lumps[i].size >> 10, (char *)lumps[i].data);
        else
            scePrintf("%s: \t%dk ", lumps[i].name, lumps[i].size >> 10);
        if (lumps[i].soundSize)
            scePrintf("\t%dk sound\n", lumps[i].soundSize >> 10);
        else
            scePrintf("\n");
        total += lumps[i].size;
    }
    scePrintf("%dk of lumps\n", total >> 10);
    return total;
}

// Start loading a lump in the background; cdProcess registers it when the
// data has arrived.
void lumpLoadAsync(char *name)
{
    void *lump;
    int lsn, size;

    if (lumpQuery(name))
        return;
    if (cdDirectoryLookup(name, &lsn, &size, 0)) {
        lump = memAlloc(((size + 0x7FF) & ~0x7FF) + 0x100, "poodle");
        cdLoadAsync(name, lump, &lumpLoadCompletionFlag, 0, 0);
        lumpLoadLump = lump;
        lumpLoadSize = size;
        strcpy(lumpLoadName, name);
    } else {
        scePrintf("!!!!!!lump not found\n");
        ASSERT(0);
    }
}

// Load a single member of a lump that is not resident: the lump's header is read, then only the member's data. Partial lumps are kept in
// the lump table with flags bit 0 set and the member name at the start of the data.
void *lumpPartialLoad(char *lumpName, char *name)
{
    LumpHeader *h;
    LumpEntry *e, *entries;
    int i, headerSize, size;
    char *data;

    if (lumpQuery(lumpName))
        return lumpFindResource(lumpName, name);

    for (i = 0; i < nmLumps; i++) {
        if (strcmp(lumpName, lumps[i].name) == 0 && (lumps[i].flags & 1)
            && strcmp(name, (char *)lumps[i].data) == 0)
            return (char *)lumps[i].data + 0x100;
    }

    h = (LumpHeader *)memAlloc(0x100000, lumps[nmLumps].name);
    cdLoad(lumpName, h, 0x8000, 0);
    entries = h->entries;
    headerSize = sectorAlign(FILE_OFFSET(entries[h->count - 1].name) + 0x80);
    if (headerSize > 0x8000)
        cdLoad(lumpName, (char *)h + 0x8000, headerSize - 0x8000, 0x8000);
    lumpInitNames(h);

    e = lumpSearch(h, name);
    if (!e) {
        memFree(h);
        return 0;
    }
    size = e->size;
    data = (char *)h + 0x100;
    size = sectorAlign(size);
    cdLoad(lumpName, data, size, FILE_OFFSET(e->offset));
    strcpy((char *)h, name);
    size = size - initFile(name, data, size) + 0x100;
    memRealloc(h, size);
    strcpy(lumps[nmLumps].name, lumpName);
    lumps[nmLumps].data = h;
    lumps[nmLumps].flags = 1;
    lumps[nmLumps].allocated = LUMP_ALLOCATED;
    lumps[nmLumps].size = size;
    lumps[nmLumps].lock = lumps[nmLumps].soundSize = 0;
    nmLumps++;
    return h;
}

// Load a whole lump from disc (if not already resident) and return it.
LumpHeader *lumpLoad(char *name)
{
    int lsn, size;

    void *found = lumpQuery(name);
    if (found)
        return (LumpHeader *)found;
    if (cdDirectoryLookup(name, &lsn, &size, 0)) {
        // boss sound banks may not take new sound memory outside their own level
        if (strcmp(name, "vamplord.lmp") == 0 && strcmp(engineCurrentLevelName, "gothic2") != 0)
            noNewVags = 1;
        if (strcmp(name, "superorc.lmp") == 0 && strcmp(engineCurrentLevelName, "ruinint1") != 0)
            noNewVags = 1;
        void *lump = memAlloc(((size + 0x7FF) & ~0x7FF) + 0x100, lumps[nmLumps].name);
        cdLoad(name, lump, 0, 0);
        lumpLoadLump = lump;
        lumpLoadSize = size;
        lumpLoadCompletionFlag = 1;
        strcpy(lumpLoadName, name);
        cdProcess();
        noNewVags = 0;
        do {} while (0);            // a debug macro that is empty here
    } else {
        scePrintf("!!!!!!lump not found\n");
        ASSERT(0);
    }
    return (LumpHeader *)lumpQuery(name);
}

void *lumpFindResource(char *lumpName, char *name)
{
    LumpHeader *lump = 0;
    LumpEntry *e;
    int i;

    for (i = 0; i < nmLumps; i++) {
        if (strcmp(lumps[i].name, lumpName) == 0) {
            if (lumps[i].flags & 1) {
                if (strcmp((char *)lumps[i].data, name) == 0)
                    return (char *)lumps[i].data + 0x100;
            } else {
                lump = (LumpHeader *)lumps[i].data;
                break;
            }
        }
    }
    if (!lump) {
        lump = lumpLoad(lumpName);
        if (!lump)
            return 0;
    }
    e = lumpSearch(lump, name);
    if (e)
        return (void *)e->offset;
    return 0;
}

// Load every lump of a glob file: the first sector is the table of contents, the lumps follow, each padded to a sector.
void lumpLoadGlob(char *name)
{
    int i = 0;
    int offset = 0x800;

    cdLoad(name, globDir, 0x800, 0);
    FlushCache(0);
    for (;;) {
        if (!globDir[i].name[0])
            break;
        int size = globDir[i].size;
        char *lumpName = globDir[i].name;
        int padded = (size + 0x7FF) & ~0x7FF;
        void *data = memAlloc(padded + 0x100, lumps[nmLumps].name);
        int soundRam;
        int newSize;

        ASSERT(data);
        cdLoad(name, data, padded, offset);
        offset += padded;
        soundRam = soundGetFreeRam();
        // boss sound banks may not take new sound memory outside their own level
        if (strcmp(lumpName, "vamplord.lmp") == 0 && strcmp(engineCurrentLevelName, "gothic2") != 0)
            noNewVags = 1;
        if (strcmp(lumpName, "superorc.lmp") == 0 && strcmp(engineCurrentLevelName, "ruinint1") != 0)
            noNewVags = 1;
        newSize = size - initLump(data) + 0x100;
        noNewVags = 0;
        memRealloc(data, newSize);
        lumps[nmLumps].size = newSize;
        lumps[nmLumps].soundSize = soundRam - soundGetFreeRam();
        lumps[nmLumps].lock = 0;
        lumps[nmLumps].flags = 0;
        // strcpy of a literal, expanded inline
        if (strcmp(lumpName, "gaydark1.lmp") == 0)
            memcpy(lumps[nmLumps].name, "faydark1.lmp", 13);
        else if (strcmp(lumpName, "gaydark2.lmp") == 0)
            memcpy(lumps[nmLumps].name, "faydark2.lmp", 13);
        else
            strcpy(lumps[nmLumps].name, lumpName);
        lumps[nmLumps].data = data;
        lumps[nmLumps].allocated = LUMP_ALLOCATED;
        nmLumps++;
        i++;
    }
}
