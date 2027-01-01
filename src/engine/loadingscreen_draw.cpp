// VIDisplayScreen16: a picture of 640 by 448 points straight from the disc to the screen.
#include "vifile.h"
#include "scegifpk.h"

extern "C" {
void *__wrap_memalign(unsigned int alignment, unsigned int size);
void __wrap_free(void *p);
void *memset(void *to, int value, __SIZE_TYPE__ size);
int printf(const char *format, ...);
int sprintf(char *to, const char *format, ...);

struct sceDmaChan;

int sceCdDiskReady(int mode);
int sceCdSearchFile(sceCdlFILE *file, const char *name);
int sceCdRead(unsigned int lsn, unsigned int sectors, void *buffer, sceCdRMode *mode);
int sceCdSync(int mode);
int sceGsSyncV(int mode);
int sceGsSyncPath(int mode, unsigned short timeout);
void sceGsResetGraph(short mode, short interlaced, short system, short field);
void sceGifPkInit(sceGifPacket *packet, void *base);
void sceGifPkReset(sceGifPacket *packet);
void sceGifPkRefLoadImage(sceGifPacket *packet, unsigned int address, unsigned int format, unsigned int width, void *data, unsigned int size, unsigned int x, unsigned int y, unsigned int w, unsigned int h);
void sceGifPkEnd(sceGifPacket *packet, unsigned int a, unsigned int b, unsigned int c);
unsigned int sceGifPkTerminate(sceGifPacket *packet);
sceDmaChan *sceDmaGetChan(int number);
void sceDmaSend(sceDmaChan *channel, void *tag);
void FlushCache(int operation);
}

extern sceCdlFILE gCdFile;
extern sceCdRMode sCdRmode;

// PC64: registers of the graphics chip
#define GS_PMODE (*(volatile unsigned long *)0x12000000)
#define GS_DISPFB1 (*(volatile unsigned long *)0x12000070)
#define GS_DISPLAY1 (*(volatile unsigned long *)0x12000080)
#define GS_DISPFB2 (*(volatile unsigned long *)0x12000090)
#define GS_DISPLAY2 (*(volatile unsigned long *)0x120000A0)
#define GS_EXTWRITE (*(volatile unsigned long *)0x120000D0)

void VIDisplayScreen16(const char *name, int index, bool now)
{
    sceGifPacket packet;
    char path[300];
    void *picture, *clear, *tags;

    picture = __wrap_memalign(64, 280 * 2048);
    tags = __wrap_memalign(64, 1024);
    clear = __wrap_memalign(64, 0xA000);
    sceCdDiskReady(0);
    sprintf(path, "\\DATA2\\%s%d.16;1", name, index);
    while (sceCdSearchFile(&gCdFile, path) != 1)
        printf("sceCdSearchFile FAIL\n");
    sCdRmode.trycount = 0;
    sCdRmode.spindlctrl = 1;
    sCdRmode.datapattern = 0;
    sCdRmode.pad = 0;
    while (sceCdRead(gCdFile.lsn, 280, picture, &sCdRmode) != 1)
        printf("CD Retry!\n");
    sceCdSync(0);
    memset(clear, 0, 0xA000);
    sceGsSyncV(0);
    if (now) {
        sceGsResetGraph(0, 1, 2, 0);
        GS_PMODE = 0x7F20;
    }
    sceGifPkInit(&packet, tags);
    sceGifPkReset(&packet);
    sceGifPkRefLoadImage(&packet, 0, 10, 10, picture, 640 * 448 * 2 / 16, 0, 0, 640, 448);
    sceGifPkEnd(&packet, 0, 0, 0);
    sceGifPkTerminate(&packet);
    sceDmaChan *channel = sceDmaGetChan(2);
    FlushCache(0);
    sceGsSyncV(0);
    sceDmaSend(channel, packet.base);
    sceGsSyncPath(0, 0);
    __wrap_free(tags);
    __wrap_free(picture);
    __wrap_free(clear);
    sceGsSyncV(0);
    GS_PMODE = 0x7F23;
    GS_DISPFB2 = 0x51400;
    GS_DISPLAY2 = 0x1BF9FF0183227C;
    GS_DISPFB1 = 0x51400;
    GS_DISPLAY1 = 0x1BF9FF0183327D;
    GS_EXTWRITE = 0;
    sceGsSyncV(0);
}
