// Unit main/drawAddToList: the draw record lists (two buffers of 2048 records, eight list heads each).
#define TEXTURE_WIDTH           // _texture::bufferWidth in texture.h
#include "../ptrint.h"
#include "texture.h"

struct _drawRecord {
    unsigned int tag;               // 0x00: the caller's sort key (28 bits)
    int flags;                      // 0x04: bit 0 = draw first, bit 1 = another record follows that belongs with this one
    _texture *texture;              // 0x08
    _drawRecord *next;              // 0x0C
};

extern int writeBuffer;             // which of the two record buffers is being filled
extern int nmDrawUsed;
extern int drawFrameNm;
extern int textureMaxBlockSize;
extern _drawRecord drawRecords[2 * 2048];
extern _drawRecord *drawHead[2][8];

// Takes the next record of the current buffer and links it into list `slot`:
// after `after` when given (the two stay together), else behind the texture's previous record for this list unless
// bit 0 of `flags` is set, else at the head. Returns the record, or 0 when the buffer is full.
_drawRecord *drawAddToList(void *tag, int slot, _texture *tex, _drawRecord *after, int flags)
{
    if (nmDrawUsed >= 2048)
        return 0;
    _drawRecord *rec = &drawRecords[(writeBuffer << 11) + nmDrawUsed++];
    if (tex && tex->blockSize >= textureMaxBlockSize)
        tex = 0;
    rec->flags = flags;
    rec->texture = tex;
#ifdef FAYDARK_PC
    rec->tag = (unsigned int)DMA_ADDRESS(tag);
#else
    rec->tag = (uptrint)tag & 0x0FFFFFFF;
#endif
    _drawRecord *prev;
    if (tex) {
        if (tex->drawFrame == drawFrameNm) {
            prev = tex->drawn[slot];
        } else {
            prev = 0;
            for (int i = 7; i >= 0; i--)
                tex->drawn[i] = 0;
            tex->drawFrame = drawFrameNm;
        }
        tex->drawn[slot] = rec;     // PC64: drawRecords has to lie in the game's memory
    } else {
        prev = 0;
    }
    if (after) {
        if (after->flags & 2)
            rec->flags |= 2;
        else
            after->flags |= 2;
        rec->next = after->next;
        after->next = rec;
        return rec;
    }
    if (prev && ((flags ^ 1) & 1)) {
        while (prev->flags & 2)
            prev = prev->next;
        rec->next = prev->next;
        prev->next = rec;
        return rec;
    }
    _drawRecord *head = drawHead[writeBuffer][slot];
    rec->next = head->next;
    head->next = rec;
    return rec;
}

extern "C" int DIntr();
extern "C" int EIntr();
int reloadDMA(int cause);
int gsIntHandler(int cause);

#include "sdk.h"
extern "C" sceDmaChan *sceDmaGetChan(int ch);
extern "C" void FlushCache(int mode);
extern "C" int AddDmacHandler(int ch, int (*handler)(int), int next);
extern "C" int EnableDmac(int ch);
extern "C" int AddIntcHandler(int cause, int (*handler)(int), int next);
extern "C" int EnableIntc(int cause);

extern sceDmaChan *dmaVif0_004868D8;
extern sceDmaChan *dmaVif1_004868DC;
extern sceDmaChan *dmaGif_004868D4;
extern int vif0HID;
extern int vif1HID;
extern int gifHID;

extern "C" int SignalSema(int sema);
extern "C" int iSignalSema(int sema);
void textureLock(_texture *tex);
void textureUnlock(_texture *tex);
void textureCacheIn(_texture *tex);
extern int endDrawSemaphore;
extern int drawSizeOverEnable;
extern char bucket;                 // the list that is being drawn (8 = all done)
extern int texDmaListFlip;          // which half of the two lists is filled next
extern int vifDmaListFlip;
extern int texDmaListPos;
extern int vifDmaListPos;
extern unsigned long long endTagVU1[16];
extern unsigned long long texDmaList[2 * 256];
extern unsigned long long vifDmaList[2 * 256];

// The registers of the DMA channels 1 (VIF1) and 2 (GIF), and the GS's status register.
#define D1_CHCR ((volatile unsigned int *)DEVICE(0x10009000))
#define D1_TADR ((volatile unsigned int *)DEVICE(0x10009030))
#define D1_ASR0 ((volatile unsigned int *)DEVICE(0x10009040))
#define D2_CHCR ((volatile unsigned int *)DEVICE(0x1000A000))
#define D2_TADR ((volatile unsigned int *)DEVICE(0x1000A030))
#define D2_ASR0 ((volatile unsigned int *)DEVICE(0x1000A040))
#define GS_CSR ((volatile unsigned long long *)DEVICE(0x12001000))
#define UNCACHED(p) ((unsigned int)(p) | 0x20000000)

// A chain of DMA tags that is being written.
struct DmaChain {
    unsigned long long *cur;        // 0x00: where the next tag goes
    unsigned long long *open;       // 0x04: the last tag that data can still be added to
    void start(unsigned long long *p) { cur = (unsigned long long *)((uptrint)p | 0x30000000); }
    void call(int addr, int irq)
    {
        cur[0] = (irq << 16) | ((unsigned long long)addr << 32) | 0x50000000;
        cur[1] = 0;
        open = 0;
        cur += 2;
    }
    void ref(int addr, unsigned short size, int irq)
    {
        cur[0] = (irq << 16) | (((unsigned long long)addr << 32) | size) | 0x30000000;
        cur[1] = 0;
        open = cur;
        cur += 2;
    }
    void end()
    {
        cur[0] = 0x70000000;
        cur[1] = 0;
        open = 0;
        cur += 2;
    }
};

// Keeps the two DMA channels busy: channel 2 loads the textures of the records of a list, channel 1 draws the records whose textures are
// there. Called with -1 to begin a frame, with -2 when the GS has finished, else with the channel that is done.
#ifdef FAYDARK_PC
extern void (*drawingLists)();
#endif
int reloadDMA(int cause)
{
#ifdef FAYDARK_PC
    // All of it drives the DMA channels of the GIF and the VIF1. Here the renderer gets the finished lists at once (port/platform/drawing.h).
    if (cause == -1 && drawingLists)
        drawingLists();
    if (cause == -1)
        SignalSema(endDrawSemaphore);
    return 1;
#else
    static char initialized = 0;
    static char readBuffer = 0;
    static int channelBusy = 0;     // bit 1 = VIF1, bit 2 = GIF
    static int channelDone = 0;
    static _drawRecord *drTexLoad;
    static _drawRecord *drTexLoaded;
    static _drawRecord *drDraw;
    static _drawRecord *drDone;
    static char sentDone = 0;
    static char donesGot = 0;
    static char donesNeeded = 0;
    static char flushing = 0;
    static char preTex = 0;
    static char preVif = 0;
    static char texTypes;           // bit 0 = there were calls, bit 1 = there were references

    if (!initialized && cause != -1) {
        asm volatile("sync\n\tei");
        return 1;
    }
    if (cause == -2) {
        if (channelDone & 2)
            donesGot++;
        else
            flushing = 0;
        *GS_CSR = 2;
    }
    if (cause == -1) {
        initialized = 1;
        readBuffer ^= 1;
        bucket = 0;
        drTexLoaded = drTexLoad = drDraw = drDone = drawHead[readBuffer][bucket]->next;
        donesNeeded = 0;
        sentDone = 0;
        channelBusy = 0;
        if (!drTexLoad)
            channelDone = 2;
        else
            channelDone = 0;
        donesGot = 0;
    }
    while (channelDone == 2 && donesGot == donesNeeded) {
        bucket++;
        if (bucket >= 8)
            break;
        drTexLoaded = drTexLoad = drDraw = drDone = drawHead[readBuffer][bucket]->next;
        donesNeeded = 0;
        channelDone = 0;
        if (!drTexLoad)
            channelDone = 2;
        donesGot = 0;
        while (drTexLoad) {
            if (drTexLoad->texture) {
                if (!drTexLoad->texture->flag18)
                    break;
                textureLock(drTexLoad->texture);
            }
            drTexLoad = drTexLoad->next;
        }
        drTexLoaded = drTexLoad;
    }
    channelBusy &= ~(1 << cause);
    if (channelBusy & 4) {
        int pos = 0;
        if (!(texTypes & 2)) {
            pos = (int)(*D2_ASR0 - ((texDmaListFlip ^ 1) << 11) - (ptrint)texDmaList) >> 4;
            pos--;
        }
        if (!(texTypes & 1)) {
            pos = (int)(*D2_TADR - ((texDmaListFlip ^ 1) << 11) - (ptrint)texDmaList) >> 4;
            pos--;
        }
        if (pos > 0 && pos < 16) {
            for (int n = pos - preTex; n > 0; n--)
                drTexLoaded = drTexLoaded->next;
            preTex = pos;
        }
    }
    if (channelBusy & 2) {
        int pos = (int)(*D1_ASR0 - ((vifDmaListFlip ^ 1) << 11) - (ptrint)vifDmaList) >> 4;
        pos--;
        if (pos > 0 && pos < 16) {
            for (int n = pos - preVif; drDone != drDraw && n > 0; n--) {
                if (drDone->texture)
                    textureUnlock(drDone->texture);
                drDone = drDone->next;
            }
            preVif = pos;
        }
    }
    if (cause == 1) {
        while (drDone != drDraw) {
            if (drDone->texture)
                textureUnlock(drDone->texture);
            drDone = drDone->next;
        }
    }
    if (cause == 2)
        drTexLoaded = drTexLoad;
    if (flushing) {
        asm volatile("sync\n\tei");
        return 1;
    }
    if (!(channelBusy & 4)) {
        DmaChain dma;
        dma.start(&texDmaList[(texDmaListFlip << 8) + texDmaListPos]);
        unsigned long long *first = dma.cur;
        int size = 0;
        texTypes = 0;
        for (int i = 0; drTexLoad; i++) {
            _texture *tex = drTexLoad->texture;
            if (!tex) {
                if (first == dma.cur)
                    drTexLoaded = drTexLoad->next;
            } else if (tex->flag18) {
                textureLock(tex);
                if (first == dma.cur)
                    drTexLoaded = drTexLoad->next;
            } else {
                textureCacheIn(tex);
                if (!tex->flag18) {
                    if (!i && !(channelBusy & 2) && drDraw == drTexLoaded) {
                        flushing = 1;
                        *D1_TADR = (uptrint)endTagVU1;
                        asm volatile("sync");
                        *D1_CHCR = 0x145;
                        channelBusy |= 2;
                    }
                    break;
                }
                textureLock(tex);
                if (tex->data) {
                    unsigned int data = UNCACHED(tex->data);
                    *(short *)(data + 0x24) = tex->flag18;
                    *(short *)(data + 0x484) = tex->flag18 + 4;
                    dma.call((ptrint)tex->data, i);
                    texTypes |= 1;
                } else {
                    unsigned int data = UNCACHED(tex->tableAt);
                    *(short *)(data + 0x14) = tex->flag18;
                    if (tex->flags & 4)
                        *(short *)(data + 0x474) = tex->flag18 + 4;
                    else if (tex->flags & 0x2000)
                        *(short *)(data + 0xB4) = tex->flag18 + 4;
                    dma.ref((ptrint)tex->tableAt, tex->size6, i);
                    texTypes |= 2;
                }
                size += tex->blockSize;
                if (drawSizeOverEnable && size > 1000) {
                    drTexLoad = drTexLoad->next;
                    break;
                }
            }
            drTexLoad = drTexLoad->next;
        }
        if (first != dma.cur) {
            dma.end();
            *D2_TADR = (uptrint)first & 0x0FFFFFFF;
            asm volatile("sync");
            *D2_CHCR = 0x105;
            preTex = 0;
            texDmaListFlip ^= 1;
            channelBusy |= 4;
        }
    }
    if (~(channelBusy | channelDone) & 2) {
        if (!drDone) {
            donesNeeded++;
            *D1_TADR = (uptrint)endTagVU1;
            asm volatile("sync");
            *D1_CHCR = 0x145;
            channelDone |= 2;
            channelBusy |= 2;
        }
        DmaChain dma;
        dma.start(&vifDmaList[(vifDmaListFlip << 8) + vifDmaListPos]);
        unsigned long long *first = dma.cur;
        for (int i = 0; drDraw != drTexLoaded && i < 6; i++) {
            _drawRecord *rec = drDraw;
            _texture *tex = rec->texture;
            if (tex) {
                unsigned long long tex0;
                if ((rec->flags & 4) || (rec->flags & 0x10)) {
                    if (rec->flags & 4) {
                        ((unsigned long long *)UNCACHED(rec->tag))[8] |= (unsigned long long)tex->flag18 << 32;
                        tex0 = tex->flag18 | ((unsigned long long)tex->bufferWidth << 14);
                    } else {
                        int page = ((tex->flag18 + 31) & ~31) >> 5;
                        *(short *)(UNCACHED(rec->tag) + 0x40) = page;
                        tex0 = ((unsigned long long)page << 5) | ((unsigned long long)tex->bufferWidth << 14);
                    }
                } else {
                    unsigned long long where =
                        (tex->flag18 + 4) | ((unsigned long long)tex->bufferWidth << 14) | ((unsigned long long)tex->flag18 << 37);
                    tex0 = where | ((unsigned long long)1 << 62);
                }
                ((unsigned long long *)UNCACHED(rec->tag))[6] = tex0;
            }
            dma.call(drDraw->tag, 0);
            drDraw = drDraw->next;
        }
        if (first != dma.cur) {
            dma.end();
            *D1_TADR = (uptrint)first & 0x0FFFFFFF;
            asm volatile("sync");
            *D1_CHCR = 0x145;
            preVif = 0;
            vifDmaListFlip ^= 1;
            channelBusy |= 2;
        }
    }
    if (bucket >= 8 && !channelBusy && !sentDone) {
        sentDone = 1;
        initialized = 0;
        if (cause == -1) {
            EIntr();
            SignalSema(endDrawSemaphore);
            DIntr();
        } else {
            iSignalSema(endDrawSemaphore);
        }
    }
    asm volatile("sync\n\tei");
    return 1;
#endif
}

// The GS interrupt handler: lets reloadDMA(-2) continue the transfer, then leaves the handler as the SDK's ExitHandler() does
// (tools/fakematch_exceptions.txt).
int gsIntHandler(int cause)
{
    reloadDMA(-2);
#ifndef FAYDARK_PC
    asm volatile("sync\n\tei");
#endif
    return 1;
}

// Builds the end-of-frame packet in endTagVU1 (a DMA tag, a VIF DIRECT
// with one GIF A+D FINISH write, padded to a quadword), hooks up the three DMA channels, resets the record lists to the
// second buffer, creates the end-of-draw semaphore and installs reloadDMA/gsIntHandler like drawRestoreInterrupts.
struct DmaCursor {
    unsigned int *cur;              // 0x00
    unsigned int *base;             // 0x04
    // The VIF codes that wait (FLUSH) and send one register to the GS (DIRECT, a GIF tag, FINISH with `id`), behind room for a tag.
    void addFinish(unsigned int wait, unsigned int id)
    {
        unsigned int *p = cur;
        p += 2;
        p[0] = wait;
        p[1] = 0x50000002;
        p[2] = 0x8001;
        p[3] = 0x10000000;
        p[4] = 0xE;
        p[5] = 0;
        p[6] = 0;
        p[7] = id;
        p[8] = 0x61;
        p[9] = 0;
        cur = p + 10;
    }
};

extern "C" void *memset(void *p, int c, __SIZE_TYPE__ n);
extern "C" int CreateSema(SemaParam *p);

void drawInit()
{
    SemaParam sema;
    DmaCursor dma;
    DmaCursor *d = &dma;
    d->cur = (unsigned int *)endTagVU1;
    d->base = d->cur;
    d->addFinish(0x11000000, 2);
    char *q = (char *)d->cur;
    while (((uptrint)q & 0xF) != 0)
        *q++ = 0;
    d->cur = (unsigned int *)q;
    *(unsigned long long *)dma.base = (((unsigned long long *)d->cur - (unsigned long long *)dma.base) - 2 >> 1) | 0x10000000;
    dmaVif0_004868D8 = sceDmaGetChan(0);
    dmaVif0_004868D8->chcr |= 0x40;
    FlushCache(0);
    dmaVif1_004868DC = sceDmaGetChan(1);
    dmaVif1_004868DC->chcr |= 0x40;
    FlushCache(0);
    dmaGif_004868D4 = sceDmaGetChan(2);
    dmaGif_004868D4->chcr &= ~0x40;
    FlushCache(0);
    writeBuffer = 1;
    nmDrawUsed = 0;
    for (int i = 0; i < 8; i++) {
        _drawRecord *r = &drawRecords[(writeBuffer << 11) + nmDrawUsed++];
        r->next = 0;
        drawHead[writeBuffer][i] = r;
    }
    memset(&sema, 0, 0x18);
    sema.maxCount = 100000;
    sema.initCount = 0;
    endDrawSemaphore = CreateSema(&sema);
    vif0HID = AddDmacHandler(0, reloadDMA, 0);
    EnableDmac(0);
    vif1HID = AddDmacHandler(1, reloadDMA, 0);
    EnableDmac(1);
    gifHID = AddDmacHandler(2, reloadDMA, 0);
    EnableDmac(2);
    AddIntcHandler(0, gsIntHandler, 0);
    EnableIntc(0);
    // PC64: registers of the GS and the GIF
    *(volatile unsigned long long *)DEVICE(0x12001010) = 0x7D00;
    *(volatile unsigned int *)DEVICE(0x10003010) = 4;
}

// Hooks the VIF0/VIF1/GIF DMA channels to reloadDMA (VIF with tag transfer on, GIF off) and the GS interrupt to
// gsIntHandler, then unmasks the GS and starts the GIF.
void drawRestoreInterrupts()
{
    dmaVif0_004868D8 = sceDmaGetChan(0);
    dmaVif0_004868D8->chcr |= 0x40;
    FlushCache(0);
    dmaVif1_004868DC = sceDmaGetChan(1);
    dmaVif1_004868DC->chcr |= 0x40;
    FlushCache(0);
    dmaGif_004868D4 = sceDmaGetChan(2);
    dmaGif_004868D4->chcr &= ~0x40;
    FlushCache(0);
    vif0HID = AddDmacHandler(0, reloadDMA, 0);
    EnableDmac(0);
    vif1HID = AddDmacHandler(1, reloadDMA, 0);
    EnableDmac(1);
    gifHID = AddDmacHandler(2, reloadDMA, 0);
    EnableDmac(2);
    AddIntcHandler(0, gsIntHandler, 0);
    EnableIntc(0);
    // PC64: registers of the GS and the GIF
    *(volatile unsigned long long *)DEVICE(0x12001010) = 0x7D00;     // hardware registers (GS IMR, GIF CTRL): volatile by nature
    *(volatile unsigned int *)DEVICE(0x10003010) = 4;
}

// The loops take each record from nmDrawUsed++ (the counter stays in a register and is stored after the loop, which
// is how retail's address arithmetic comes out); the record's link is cleared before the head is set.
// Points the eight list heads of the current buffer at their first record and empties the lists.
void drawListClear()
{
    int buf = writeBuffer;
    nmDrawUsed = 0;
    for (int i = 0; i < 8; i++) {
        _drawRecord *r = &drawRecords[(buf << 11) + nmDrawUsed++];
        r->next = 0;
        drawHead[buf][i] = r;
    }
}

// Switches to the other record buffer, clears its lists and starts the DMA with interrupts off.
void drawStart()
{
    writeBuffer ^= 1;
    nmDrawUsed = 0;
    int buf = writeBuffer;
    for (int i = 0; i < 8; i++) {
        _drawRecord *r = &drawRecords[(buf << 11) + nmDrawUsed++];
        r->next = 0;
        drawHead[buf][i] = r;
    }
    DIntr();
    reloadDMA(-1);
    EIntr();
}

extern "C" int WaitSema(int sema);
extern "C" int RemoveDmacHandler(int ch, int id);
extern "C" int DisableDmac(int ch);
extern "C" int RemoveIntcHandler(int cause, int id);
extern "C" int DisableIntc(int cause);
extern int endDrawSemaphore;
extern int gsHID;

// Waits until the GS has finished the last frame's packet (the end-of-draw semaphore is signalled by reloadDMA).
void drawWaitFinished() { WaitSema(endDrawSemaphore); }

void drawDumpLog() {}

// Unhooks the three DMA channels and the GS interrupt again.
void drawRemoveInterrupts()
{
    RemoveDmacHandler(0, vif0HID);
    DisableDmac(0);
    RemoveDmacHandler(1, vif1HID);
    DisableDmac(1);
    RemoveDmacHandler(2, gifHID);
    DisableDmac(2);
    RemoveIntcHandler(0, gsHID);
    DisableIntc(0);
}
