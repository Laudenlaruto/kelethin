// ClearVRAM: one sprite of a colour over the whole of the memory of the picture.
#include "../ptrint.h"
#include "scegifpk.h"

extern "C" {
void *__wrap_memalign(unsigned int alignment, unsigned int size);
void __wrap_free(void *p);
int printf(const char *format, ...);
void exit(int code);

struct sceDmaChan;

int sceGsSyncV(int mode);
int sceGsSyncPath(int mode, unsigned short timeout);
int sceGszbufaddr(short format, short width, short height);
void sceGifPkInit(sceGifPacket *packet, void *base);
void sceGifPkReset(sceGifPacket *packet);
void sceGifPkAddGsData(sceGifPacket *packet, unsigned long data);
unsigned int sceGifPkTerminate(sceGifPacket *packet);
unsigned int sceGifPkSize(sceGifPacket *packet);
sceDmaChan *sceDmaGetChan(int number);
void sceDmaSendN(sceDmaChan *channel, void *data, int size);
void FlushCache(int operation);
}

extern sceDmaChan *dmaGIF;

// PC64: registers of the PS2
#define GS_PMODE (*(volatile unsigned long *)0x12000000)

// The registers that a packet can set.
enum { GS_PRIM = 0, GS_RGBAQ = 1, GS_XYZF2 = 4, GS_XYOFFSET_1 = 24, GS_PRMODECONT = 26, GS_SCISSOR_1 = 64, GS_TEST_1 = 71, GS_FRAME_1 = 76, GS_ZBUF_1 = 78 };

void ClearVRAM(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
    sceGifPacket packet;

    GS_PMODE = 0xA0;
    sceGsSyncV(0);
    sceGsSyncV(0);
    sceGsSyncV(0);
    sceGsSyncV(0);
    sceGsSyncV(0);
    dmaGIF = sceDmaGetChan(2);
    void *data = __wrap_memalign(64, 240);
    if (!data) {
        printf("ERROR: Not enough memory! line:(%d), file:(%s)\n", 50, "../ee_support_dll/viglobalee.cpp");
        exit(0);
    }
    sceGifPkInit(&packet, data);
    sceGifPkReset(&packet);
    sceGifPkAddGsData(&packet, (1L << 60) | (1 << 15) | 10);
    sceGifPkAddGsData(&packet, 14);
    sceGifPkAddGsData(&packet, 1);
    sceGifPkAddGsData(&packet, GS_PRMODECONT);
    sceGifPkAddGsData(&packet, 16 << 16);
    sceGifPkAddGsData(&packet, GS_FRAME_1);
    sceGifPkAddGsData(&packet, sceGszbufaddr(0, 640, 224) | (0x31L << 24) | (1L << 32));
    sceGifPkAddGsData(&packet, GS_ZBUF_1);
    sceGifPkAddGsData(&packet, 0);
    sceGifPkAddGsData(&packet, GS_XYOFFSET_1);
    sceGifPkAddGsData(&packet, (1024L << 16) | (1024L << 48));
    sceGifPkAddGsData(&packet, GS_SCISSOR_1);
    sceGifPkAddGsData(&packet, 3 << 16);
    sceGifPkAddGsData(&packet, GS_TEST_1);
    sceGifPkAddGsData(&packet, 6);
    sceGifPkAddGsData(&packet, GS_PRIM);
    sceGifPkAddGsData(&packet, (unsigned long)red | ((unsigned long)green << 8) | ((unsigned long)blue << 16) | ((unsigned long)alpha << 24) | (0x3F80UL << 48));
    sceGifPkAddGsData(&packet, GS_RGBAQ);
    sceGifPkAddGsData(&packet, 0);
    sceGifPkAddGsData(&packet, GS_XYZF2);
    sceGifPkAddGsData(&packet, (1024 << 4) | ((unsigned long)(1024 << 4) << 16));
    sceGifPkAddGsData(&packet, GS_XYZF2);
    sceGifPkTerminate(&packet);
    FlushCache(0);
    int size = sceGifPkSize(&packet);
    sceDmaSendN(dmaGIF, (void *)((uptrint)packet.base & 0x0FFFFFFF), size);
    sceGsSyncPath(0, 0);
    __wrap_free(data);
    GS_PMODE = 0xA1;
    sceGsSyncV(0);
    sceGsSyncV(0);
    sceGsSyncV(0);
    sceGsSyncV(0);
    sceGsSyncV(0);
}
