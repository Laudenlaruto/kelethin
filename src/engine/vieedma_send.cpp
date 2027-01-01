// The EE: its DMA channels, the modules of the IOP, waiting, and what the file system does not have.
#include "../ptrint.h"
#include "eekernel.h"
#include "vistring.h"

struct sceDmaChan;

extern "C" {
int printf(const char *format, ...);
int sceDmaReset(int mode);
sceDmaChan *sceDmaGetChan(int channel);
void sceDmaSendN(sceDmaChan *channel, void *data, int size);
int sceSifLoadModule(const char *name, int size, const char *arguments);
int CreateSema(SemaParam *parameters);
int DeleteSema(int id);
int WaitSema(int id);
int SetAlarm(unsigned short time, void (*callback)(int, unsigned short, void *), void *data);
}

// PC64: registers of the PS2
#define D_STAT ((volatile unsigned int *)0x1000E010)
#define D_PCR ((volatile unsigned int *)0x1000E020)

void VIEEDMAReset()
{
    sceDmaReset(1);
    *D_PCR |= 2;
}

void VIEEDMASendN(int channel, void *data, int size)
{
    sceDmaChan *dma = sceDmaGetChan(channel);
    if (channel == 1) {
        *D_STAT = 2;
        return sceDmaSendN(dma, data, size);
    }
    sceDmaSendN(dma, data, size);
}

// Until it is there.
// (a goto, not a loop: retail has none of the nops that our compiler puts in front of a loop, 29 instructions against 31)
#ifdef FAYDARK_PC              // the original says void, and who loads a module while the game runs finds its number all the same
int VIEELoadIrx(const char *name, int size, const char *arguments)
#else
void VIEELoadIrx(const char *name, int size, const char *arguments)
#endif
{
    char path[256];
    printf("Loading module %s\n", name);
    VIString::snprintf(path, sizeof(path), "cdrom0:\\MODULES\\%s;1", name);
again:
#ifdef FAYDARK_PC
    int id = sceSifLoadModule(path, size, arguments);
    if (id < 0)
        goto again;
    return id;
#else
    if (sceSifLoadModule(path, size, arguments) < 0)
        goto again;
#endif
}

void VIEELoadIrx2(const char *name, int size, const char *arguments)
{
    char path[256];
    printf("Loading module %s\n", name);
    VIString::snprintf(path, sizeof(path), "cdrom0:\\MODULES2\\%s;1", name);
again:
    if (sceSifLoadModule(path, size, arguments) < 0)
        goto again;
}

void VIEEFileDelayTh(int id, unsigned short time, void *semaphore);

void VIEEFileDelay(int time)
{
    SemaParam parameters;
    parameters.maxCount = 1;
    parameters.initCount = 0;
    parameters.option = 0;
    int semaphore = CreateSema(&parameters);
    SetAlarm(time, VIEEFileDelayTh, (void *)(ptrint)semaphore);
    WaitSema(semaphore);
    DeleteSema(semaphore);
}

// The library asks for it; there are no descriptors to control.
extern "C" int fcntl(int fd, ...)
{
    return 1;
}

extern "C" int _fcntl(int fd, ...)
{
    return 1;
}
