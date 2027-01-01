// srs/VIMemCardStatus: the memory card, its directory of the game, and the files in it.
#include "../ptrint.h"
#include "viicondefinition.h"

extern "C" {
int printf(const char *format, ...);
int sprintf(char *to, const char *format, ...);
int strcmp(const char *a, const char *b);
char *strcpy(char *to, const char *from);
void *__wrap_memalign(unsigned int alignment, unsigned int size);
void free(void *p);
int sceGsSyncV(int mode);
int sceMcGetInfo(int port, int slot, int *type, int *room, int *format);
int sceMcSync(int mode, int *command, int *result);
int sceMcOpen(int port, int slot, const char *name, int mode);
int sceMcClose(int file);
int sceMcRead(int file, void *data, int size);
int sceMcWrite(int file, const void *data, int size);
int sceMcFlush(int file);
int sceMcMkdir(int port, int slot, const char *name);
int sceMcDelete(int port, int slot, const char *name);
int sceMcGetDir(int port, int slot, const char *name, unsigned int mode, int count, void *table);
}

struct VIMemCardDirEntry {
    char name[32];
};

// An entry of a directory, as the library gives it.
struct VIMemCardFile {
    int times[4];
    unsigned int size;          // 0x10
    int attributes[3];
    char name[32];              // 0x20
};

enum { ASYNC_READ, ASYNC_WRITE, ASYNC_PAD };

extern char sProductId[];
extern char sProductTitle[];
extern char sListIcon[0x1CDD8];
extern int sMemCardInitialized;
extern int sAsyncFd;
extern int sAsyncMode;

static VIIconDefinition sIconDefinition;

int VIMemCardIsPrepared();
int VIMemCardPad(int room);
int VIMemCardReadFileAsync(const char *name, void *data, int size);
int VIMemCardWriteFileAsync(const char *name, const void *data, int size);
int VIMemCardWriteFile(const char *name, const void *data, int size);
int VIMemCardDeleteFile(const char *name);

const char *VIMemCardProductId()
{
    return sProductId;
}

inline int VIMemCardLazyInit()
{
    if (!sMemCardInitialized) {
        sAsyncFd = -1;
        sIconDefinition.SetTitle(sProductTitle);
        sIconDefinition.SetIcon(sListIcon, sizeof(sListIcon));
        sMemCardInitialized = 1;
    }
    return 0;
}

int VIMemCardStatus(int *room)
{
    int type;
    int clusters;
    int format;
    int result;
    VIMemCardLazyInit();
    while (sceMcGetInfo(0, 0, &type, &clusters, &format) != 0)
        ;
    int done;
    while ((done = sceMcSync(1, 0, &result)) == 0)
        sceGsSyncV(0);
    if (type == 1)
        return 5;
    if (done < 0)
        return 5;
    if (room)
        *room = clusters;
    if (result < -9)
        return 1;
    switch (result) {
    case 0:
        return format ? 0 : 2;
    case -1:
        return format ? 3 : 4;
    case -2:
        return 2;
    case -5:
        return 5;
    }
    return 0;
}

int VIMemCardPrepare(int room)
{
    int command;
    int result;
    char path[256];
    int status = VIMemCardStatus(0);
    sprintf(path, "/%s", VIMemCardProductId());
    if (status != 0)
        return -1;
    result = VIMemCardIsPrepared();
    if (result < 0)
        return -1;
    if (result == 1)
        return 0;
    sceMcMkdir(0, 0, path);
    sceMcSync(0, &command, &result);
    if (result < -9)
        return -1;
    printf("prepare result: %d\n", result);
    switch (result) {
    case -3:
        return -2;
    case -2:
    case -5:
        return -1;
    }
    int fd;
    sprintf(path, "/%s/icon.sys", VIMemCardProductId());
    sceMcOpen(0, 0, path, 514);
    sceMcSync(0, &command, &result);
    if (result == -3)
        return -2;
    if (result < 0)
        return -1;
    fd = result;
    sceMcWrite(fd, &sIconDefinition, 964);
    sceMcFlush(fd);
    sceMcSync(0, &command, &result);
    if (result == -3)
        return -2;
    if (result < 0)
        return -1;
    sceMcClose(fd);
    sceMcSync(0, &command, &result);
    if (result < 0)
        return -1;
    sprintf(path, "/%s/%s", VIMemCardProductId(), sIconDefinition.icon);
    sceMcOpen(0, 0, path, 514);
    sceMcSync(0, &command, &result);
    if (result == -3)
        return -2;
    if (result < 0)
        return -1;
    fd = result;
    sceMcWrite(fd, sIconDefinition.iconData, sIconDefinition.iconSize);
    sceMcFlush(fd);
    sceMcSync(0, &command, &result);
    if (result == -3)
        return -2;
    if (result < 0)
        return -1;
    sceMcClose(fd);
    sceMcSync(0, &command, &result);
    if (result < 0)
        return -1;
    if (room > 0) {
        result = VIMemCardPad(room);
        if (result < 0)
            return result;
    }
    if (room < 0)
        return 0;
    sprintf(path, "/%s/%s", VIMemCardProductId(), VIMemCardProductId());
    sceMcOpen(0, 0, path, 514);
    sceMcSync(0, &command, &result);
    if (result == -3)
        return -2;
    if (result < 0)
        return -1;
    fd = result;
    strcpy(path, "12345678");
    sceMcWrite(fd, path, 8);
    sceMcFlush(fd);
    sceMcSync(0, &command, &result);
    if (result == -3)
        return -2;
    if (result < 0)
        return -1;
    sceMcClose(fd);
    sceMcSync(0, &command, &result);
    return result < 0 ? -1 : 0;
}

// Fills the card up to the room the game wants, so that nothing else takes it.
int VIMemCardPad(int room)
{
    int command;
    int result;
    char path[256];
    VIMemCardFile *files = (VIMemCardFile *)__wrap_memalign(64, 18 * sizeof(VIMemCardFile));
    VIMemCardLazyInit();
    sprintf(path, "/%s/*", VIMemCardProductId());
    result = sceMcGetDir(0, 0, path, 0, 18, files);
    sceMcSync(0, &command, &result);
    if (result < 0) {
        free(files);
        return -1;
    }
    int used = 0;
    int i;
    for (i = 0; i < result; i++)
        used += (files[i].size + 1023) / 1024;
    used += result / 2;
    used += 2;
    used = room - used;
    char *data = new char[used * 1024];
    for (i = 0; i < used * 1024; i++)
        data[i] = 0;
    result = VIMemCardWriteFile("pad.dat", data, used * 1024);
    free(files);
    if (data)
        delete[] data;
    return result;
}

int VIMemCardPadAsync(int room)
{
    int command;
    int result;
    char path[256];
    sAsyncMode = ASYNC_PAD;
    VIMemCardFile *files = (VIMemCardFile *)__wrap_memalign(64, 18 * sizeof(VIMemCardFile));
    VIMemCardLazyInit();
    sprintf(path, "/%s/*", VIMemCardProductId());
    result = sceMcGetDir(0, 0, path, 0, 18, files);
    sceMcSync(0, &command, &result);
    if (result < 0) {
        free(files);
        return -1;
    }
    int used = 0;
    int i;
    for (i = 0; i < result; i++)
        used += (files[i].size + 1023) / 1024;
    used += result / 2;
    used += 2;
    used = room - used;
    char *data = new char[used * 1024];
    for (i = 0; i < used * 1024; i++)
        data[i] = 0;
    sprintf(path, "/%s/%s", VIMemCardProductId(), "pad.dat");
    sceMcOpen(0, 0, path, 514);
    sceMcSync(0, &command, &result);
    if (result == -3) {
        free(files);
        if (data)
            delete[] data;
        return -2;
    }
    if (result < 0) {
        free(files);
        if (data)
            delete[] data;
        return -1;
    }
    sAsyncFd = result;
    sceMcWrite(sAsyncFd, data, used * 1024);
    free(files);
    if (data)
        delete[] data;
    return 0;
}

// 0 while the card works, 1 when it has finished.
int VIMemCardAsyncIdle()
{
    int command;
    int result;
    int idle = 1;
    int done = sceMcSync(1, &command, &result);
    if (done == -1)
        return 1;
    if (done == 0)
        return 0;
    if (result < 0) {
        sAsyncFd = -1;
        return -1;
    }
    if (sAsyncFd != -1) {
        if (sAsyncMode != ASYNC_READ) {
            sceMcFlush(sAsyncFd);
            sceMcSync(0, &command, &result);
        } else {
            idle = result ? result : -1;
        }
        if (result < 0) {
            sAsyncFd = -1;
            return -1;
        }
        sceMcClose(sAsyncFd);
        sceMcSync(0, &command, &result);
        if (result < 0) {
            sAsyncFd = -1;
            return -1;
        }
        sAsyncFd = -1;
    }
    return idle;
}

int VIMemCardGetDir(VIMemCardDirEntry *entries, int max)
{
    int command;
    int result;
    char path[256];
    VIMemCardFile *files = (VIMemCardFile *)__wrap_memalign(64, 18 * sizeof(VIMemCardFile));
    VIMemCardLazyInit();
    sprintf(path, "/%s/*", VIMemCardProductId());
    result = sceMcGetDir(0, 0, path, 0, 18, files);
    sceMcSync(0, &command, &result);
    if (result == -4) {
        free(files);
        return -2;
    }
    if (result < 0) {
        free(files);
        return -1;
    }
    int count = LESSER(result, max);
    count = LESSER(count, 18);
    int found = count;
    for (int i = 0; i < count; i++) {
        const char *name = files[i].name;
        if (strcmp(name, ".") == 0)
            found--;
        else if (strcmp(name, "..") == 0)
            found--;
        else if (strcmp(name, VIMemCardProductId()) == 0)
            found--;
        else if (strcmp(name, "pad.dat") == 0)
            found--;
        else {
            strcpy(entries->name, name);
            entries++;
        }
    }
    free(files);
    return found;
}

int VIMemCardReadFileAsync(const char *name, void *data, int size)
{
    int command;
    int result;
    char path[256];
    sAsyncMode = ASYNC_READ;
    VIMemCardLazyInit();
    sprintf(path, "/%s/%s", VIMemCardProductId(), name);
    sceMcOpen(0, 0, path, 1);
    sceMcSync(0, &command, &result);
    if (result == -4)
        return -2;
    if (result < 0)
        return -1;
    sAsyncFd = result;
    sceMcRead(sAsyncFd, data, size);
    return 0;
}

int VIMemCardReadFile(const char *name, void *data, int size)
{
    int command;
    int result;
    VIMemCardLazyInit();
    result = VIMemCardReadFileAsync(name, data, size);
    if (result < 0)
        return result;
    sceMcSync(0, &command, &result);
    char path[256];             // not used: retail's frame (0x140 bytes) has room for it behind command and result
    int read = result;
    if (read == -3)
        return -2;
    if (read < 0)
        return -1;
    sceMcClose(sAsyncFd);
    sceMcSync(0, &command, &result);
    return result < 0 ? -1 : read;
}

int VIMemCardWriteFileAsync(const char *name, const void *data, int size)
{
    int command;
    int result;
    char path[256];
    sAsyncMode = ASYNC_WRITE;
    VIMemCardLazyInit();
    sprintf(path, "/%s/%s", VIMemCardProductId(), name);
    sceMcOpen(0, 0, path, 514);
    sceMcSync(0, &command, &result);
    if (result == -3)
        return -2;
    if (result < 0) {
        printf("mc write open error: %d\n", result);
        return -1;
    }
    sAsyncFd = result;
    sceMcWrite(sAsyncFd, data, size);
    return 0;
}

int VIMemCardWriteFile(const char *name, const void *data, int size)
{
    int command;
    int result;
    VIMemCardLazyInit();
    result = VIMemCardWriteFileAsync(name, data, size);
    if (result < 0)
        return result;
    sceMcFlush(sAsyncFd);
    sceMcSync(0, &command, &result);
    if (result == -3)
        return -2;
    if (result < 0)
        return -1;
    sceMcClose(sAsyncFd);
    sceMcSync(0, &command, &result);
    return result < 0 ? -1 : 0;
}

int VIMemCardDeleteFile(const char *name)
{
    int result;
    char path[256];
    VIMemCardLazyInit();
    sprintf(path, "/%s/%s", VIMemCardProductId(), name);
    sceMcDelete(0, 0, path);
    while (sceMcSync(1, 0, &result) == 0)
        sceGsSyncV(0);
    if (result == -4)
        return -2;
    return result < 0 ? -1 : 0;
}

int VIMemCardIsPrepared()
{
    return 1;
}

int VIMemCardUnpad()
{
    VIMemCardLazyInit();
    return VIMemCardDeleteFile("pad.dat");
}
