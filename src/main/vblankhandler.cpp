// Unit main/vblankHandler: the engine's frame loop support (vertical blank, display lists, task list, IOP reboot).
//
// The functions stand in the original's order. The file needs -finline-functions: the small ones come out behind the large ones, and those defined
// above a caller are expanded in it (engineGetIOPModuleName in initSif, _engineCheckStack in engineFrameEnd but not in engineInit).
#define PACKET_BUILDER          // Packet's member functions (light.h)
#include "../ptrint.h"
#include "resource.h"
#include "texture.h"
#include "light.h"          // Packet

extern "C" int scePadEnd(void);
extern "C" int WaitSema(int sema);

void UnpreparePowerOff(void);
void soundSleep(void);
void soundRestore(bool restart);
void initSif(void);
void padInit(void);
void cdInit(void);

extern volatile int vblankCount;        // counts the vertical blanks (written by the vblank handler)
extern int vblankSemaphore2;            // signalled by the vblank handler
extern volatile unsigned char vblankField; // the field the last blank ended
extern int trippleBufferMode;
extern char nextFrameDrop;
extern int lastFrameVBlankCount_00486A38;

extern "C" int iSignalSema(int sema);
extern "C" int sceDmaSend(struct sceDmaChan *channel, void *packet);
extern "C" int sceGsSyncPath(int mode, int timeout);
extern int vblankSemaphore;
extern signed char specialMpegMode;
extern int engineDisplayDisable;
extern int displayBuffer1StartAddress;
extern int displayBuffer2StartAddress;
#include "sdk.h"
extern struct sceDmaChan *dmaGif_00486A3C;
extern bool fullFrameMode;

// A finished frame, waiting to be shown.
struct DrawnFrame {
    int waiting;                // 0x00
    int full;                   // 0x04: drawn with all 448 lines
    int field;                  // 0x08: else the field it was drawn for
    int number;                 // 0x0C: drawFrameNm
};

struct DrawState {
    int drawing;                // 0x00: a frame is being drawn
    int full;                   // 0x04: its mode and field
    int field;                  // 0x08
    int started;                // 0x0C
    int lastFull;               // 0x10: the same of the frame before (0 when none was drawn)
    int lastField;              // 0x14
    DrawnFrame frames[2];       // 0x18: one per display buffer
    int shown;                  // 0x38: the number of the frame on the screen
    int shownFrame;             // 0x3C: and which of the two it is
};
extern volatile DrawState draw;

// What a register of the GS's privileged set is written to.
// Where the EE writes past its cache.
#ifdef FAYDARK_PC
#define UNCACHED(p) (p)
#else
#define UNCACHED(p) ((uptrint)(p) | 0x30000000)
#endif

// PC64: the GS's registers are not there
#define GS_PRIV(offset) (*(volatile unsigned long *)DEVICE(0x12000000 + (offset)))

// Waits until the writes are done and lets interrupts in again: how an interrupt handler of the EE has to end.
static inline void endInterrupt()
{
#ifndef FAYDARK_PC
    asm volatile("sync");
    asm volatile("ei");
#endif
}

// The vertical blank: switches the display on or off, shows the oldest frame that is newer than the one on the screen (in full or field mode), then
// counts the blank.
int vblankHandler(int cause)
{
    if (engineDisplayDisable)
        GS_PRIV(0) = 0;
    else
        GS_PRIV(0) = 2;
    if (specialMpegMode) {
        vblankField = (unsigned char)(GS_PRIV(0x1000) >> 13) & 1;
        vblankCount++;
        iSignalSema(vblankSemaphore);
        iSignalSema(vblankSemaphore2);
        endInterrupt();
        return 0;
    }
    int next = -1;
    int number = 0x7FFFFFFF;
    for (int i = 0; i < 2; i++) {
        if (draw.frames[i].number > draw.shown && draw.frames[i].number < number) {
            next = i;
            number = draw.frames[i].number;
        }
    }
    if (next != -1) {
        draw.shown = number;
        draw.shownFrame = next;
        if (draw.frames[next].full) {
            GS_PRIV(0x20) = 1;
            GS_PRIV(0x70) = (displayBuffer1StartAddress >> 13) | 0x1400 | (1UL << 43);
            GS_PRIV(0x90) = (displayBuffer1StartAddress >> 13) | 0x1400;
            GS_PRIV(0x80) = 0x1BE9FF0183227C;
            GS_PRIV(0xA0) = 0x1BE9FF0183227C;
        } else {
            GS_PRIV(0x20) = 3;
            if (next)
                GS_PRIV(0x90) = (displayBuffer2StartAddress >> 13) | 0x1400;
            else
                GS_PRIV(0x90) = (displayBuffer1StartAddress >> 13) | 0x1400;
        }
    }
    vblankField = (unsigned char)(GS_PRIV(0x1000) >> 13) & 1;
    vblankCount++;
    iSignalSema(vblankSemaphore);
    iSignalSema(vblankSemaphore2);
    endInterrupt();
    return 0;
}

extern const char D_00463FD0[];         // "cdrom0:\\bg\\0mod\\%s;1"
extern const char D_00463FE8[];         // "load iop module '%s'\n"

// The disc path of an IOP module (upper case after the device name), in a buffer of its own.
char *engineGetIOPModuleName(char *name)
{
    static char buffer[0x50];
    sprintf(buffer, D_00463FD0, name);
    for (char *p = buffer + 7; *p; p++)
        *p = toupper(*p);
    scePrintf(D_00463FE8, buffer);
    return buffer;
}

extern char D_00464030[];         // "sio2man.irx"
extern char D_00464040[];         // "mtapman.irx"
extern char D_00464050[];         // "mcman.irx"
extern char D_00464060[];         // "mcserv.irx"
extern char D_00464070[];         // "padman.irx"
extern char D_00464080[];         // "cdvdstm.irx"
extern char D_00464090[];         // "libsd.irx"
extern char D_004640A0[];         // "sdrdrv.irx"
extern char D_004640B0[];         // "hello.irx"
extern char D_004640C0[];         // "usbd.irx"
extern char D_00464100[];         // "lgkbm.irx"
extern char D_00464110[];         // "lgaud.irx"
extern char D_00464120[];         // "dev9.irx"
extern char D_00464130[];         // "netcnf.irx"
extern char D_004641A0[];         // "inet.irx"
extern char D_004641B0[];         // "inetctl.irx"
extern char D_004641D8[];         // "msifrpc.irx"
extern char D_004641E8[];         // "libnet.irx"
extern char D_004641F8[];         // "eznetctl.irx"
extern char D_00464208[];         // "eznetcnf.irx"
extern const char D_00464000[];         // "cdrom0:\\BG\\0MOD\\DNAS280.IMG;1"
extern const char D_00464020[];         // "maxstream=%d"
extern const char D_004640D0[];         // "hub=1\0dev=11\0ed=32\0gtd=64\0itd=64\0ioreq=128"
extern const char D_00464140[];         // "icon=cdrom0:\\CONF\\NETICON\\JAPANESE\\SYS_NET.ICO\0iconsys=...\\ICON.SYS"
extern const char D_004641C0[];         // "-no_auto\0-no_decode"
extern const char D_00464218[];         // "Can't load iop modules!\n"
extern "C" void sceSifInitRpc(int mode);
extern "C" int sceSifRebootIop(const char *image);
extern "C" int sceSifSyncIop(void);
extern "C" void sceSifLoadFileReset(void);
extern "C" int sceSifLoadModule(const char *path, int args, const char *argp);
extern "C" void sceSifInitIopHeap(void);
extern "C" void sceFsReset(void);
extern "C" void exit(int code);
extern "C" int sceCdInit(int mode);
extern "C" int sceCdMmode(int media);
void PreparePowerOff(void);
void textSystemInit(void);
void commSystemInit(void);

// Reboots the IOP with the disc's image and loads the modules the game needs; gives up when one can't be loaded.
void initSif(void)
{
    char maxStreams[0x20];

    sceSifInitRpc(0);
    sceCdInit(0);
    while (!sceSifRebootIop(D_00464000))
        ;
    while (!sceSifSyncIop())
        ;
    sceSifInitRpc(0);
    sceSifLoadFileReset();
    sceFsReset();
    sceCdInit(0);
    sceCdMmode(2);
    sprintf(maxStreams, D_00464020, 0x500);
    if (sceSifLoadModule(engineGetIOPModuleName(D_00464030), 0, 0) < 0 ||
        sceSifLoadModule(engineGetIOPModuleName(D_00464040), 0, 0) < 0 ||
        sceSifLoadModule(engineGetIOPModuleName(D_00464050), 0, 0) < 0 ||
        sceSifLoadModule(engineGetIOPModuleName(D_00464060), 0, 0) < 0 ||
        sceSifLoadModule(engineGetIOPModuleName(D_00464070), 0, 0) < 0 ||
        sceSifLoadModule(engineGetIOPModuleName(D_00464080), 0, 0) < 0 ||
        sceSifLoadModule(engineGetIOPModuleName(D_00464090), 0, 0) < 0 ||
        sceSifLoadModule(engineGetIOPModuleName(D_004640A0), 0, 0) < 0 ||
        sceSifLoadModule(engineGetIOPModuleName(D_004640B0), 0, 0) < 0 ||
        sceSifLoadModule(engineGetIOPModuleName(D_004640C0), 0x2B, D_004640D0) < 0 ||
        sceSifLoadModule(engineGetIOPModuleName(D_00464100), 0, 0) < 0 ||
        sceSifLoadModule(engineGetIOPModuleName(D_00464110), strlen(maxStreams) + 1, maxStreams) < 0 ||
        sceSifLoadModule(engineGetIOPModuleName(D_00464120), 0, 0) < 0 ||
        sceSifLoadModule(engineGetIOPModuleName(D_00464130), 0x5E, D_00464140) < 0 ||
        sceSifLoadModule(engineGetIOPModuleName(D_004641A0), 0, 0) < 0 ||
        sceSifLoadModule(engineGetIOPModuleName(D_004641B0), 0x14, D_004641C0) < 0 ||
        sceSifLoadModule(engineGetIOPModuleName(D_004641D8), 0, 0) < 0 ||
        sceSifLoadModule(engineGetIOPModuleName(D_004641E8), 0, 0) < 0 ||
        sceSifLoadModule(engineGetIOPModuleName(D_004641F8), 0, 0) < 0 ||
        sceSifLoadModule(engineGetIOPModuleName(D_00464208), 0, 0) < 0) {
        scePrintf(D_00464218);
        exit(0);
    }
    PreparePowerOff();
    textSystemInit();
    commSystemInit();
    sceSifInitIopHeap();
}

extern "C" int sceDmaSync(struct sceDmaChan *channel, int mode, int timeout);
extern "C" int sceGsSyncV(int mode);
extern struct sceDmaChan *dmaVif0_00486A40;
extern struct sceDmaChan *dmaVif1_00486A44;
extern char loadVU0Program[];
extern char loadVU1Program[];

// Writes FBRST, the VU's reset and break register.
#ifndef FAYDARK_PC
static inline void setFbrst(int bits) { asm volatile("ctc2 %0,$vi28" : : "r"(bits)); }
#else
static inline void setFbrst(int bits) {}         // PC64: there are no vector units
#endif

// Loads the programs of the two vector units and sets the VIFs and the GIF up (path 3 may be interrupted; the first quadword of a GIF tag at the end
// of the VU1's memory).
void initVIF(void)
{
    Packet other;           // retail keeps 16 bytes of stack that nothing touches (0x18f118)
    setFbrst(0x400);
    sceDmaSend(dmaVif1_00486A44, loadVU1Program);
    sceDmaSync(dmaVif1_00486A44, 0, 0);
    sceDmaSend(dmaVif0_00486A40, loadVU0Program);
    sceDmaSync(dmaVif0_00486A40, 0, 0);
    FlushCache(0);
    sceGsSyncPath(0, 0);
    // PC64: registers of the VIFs and the VU1's memory
    *(volatile int *)DEVICE(0x10003820) = 2;
    *(volatile int *)DEVICE(0x10003C20) = 2;
    sceGsSyncV(0);
    sceGsSyncV(0);
    *(int *)DEVICE(0x1100FFB4) = 0x30AE4000;
    *(int *)DEVICE(0x1100FFB8) = 0x30BE4000;
    *(int *)DEVICE(0x1100FF60) = 0x8000;
    *(int *)DEVICE(0x1100FF64) = 0;
    *(int *)DEVICE(0x1100FF68) = 0;
    *(int *)DEVICE(0x1100FF6C) = 0;
}

// Waits for the next vertical blank. Returns the field it belongs to.
int engineSyncVBlank(void)
{
    int count = vblankCount;
    while (vblankCount == count)
        WaitSema(vblankSemaphore2);
    return (signed char)vblankField;
}

extern char copyScreen[];              // the packet that copies the screen back for the supersampling
extern unsigned *copyScreenFrame;       // places in it that change from frame to frame
extern unsigned *copyScreenColor;
extern unsigned char *copyScreenAlpha;
extern int engineDrawBufferStartAddress;

// Opens a DMA block without VIF codes.
static inline void openCnt(Packet &p)
{
    p.tag = p.cur;
    ((unsigned long *)p.cur)[1] = 0;
    p.cur += 4;
}
// The same scissor for both drawing contexts.
static inline void setScissors(Packet &p, int x0, int y0, int x1, int y1)
{
    p.scissor(x0, y0, x1, y1);
    p.scissor2(x0, y0, x1, y1);
}
static inline void setOffsets(Packet &p, int x, int y)
{
    p.setReg(0x18, x | ((long)y << 32));
    p.setReg(0x19, x | ((long)y << 32));
}
static inline void setTex(Packet &p, int reg, int tbp, int tbw, int psm, int tw, int th, int tcc, int tfx, int cbp, int cpsm, int csa, int cld)
{
    p.setReg(reg, (long)(tbp | (tbw << 14) | (psm << 20) | (tw << 26)) | ((long)th << 30) | ((long)tcc << 34) | ((long)tfx << 35) | ((long)cbp << 37) |
                      ((long)cpsm << 51) | ((long)csa << 56) | ((long)cld << 61));
}
static inline void setXYZ(Packet &p, int x, int y, int z) { p.setReg(GS_XYZ2, x | ((long)y << 16) | ((long)z << 32)); }
// A place on the finished screen (its corner lies at (2048 - 320, 2048 - 112)).
static inline void setScreenXY(Packet &p, int x, int y) { setXYZ(p, x + 0x6C00, y + 0x7900, 10); }
// BITBLTBUF: from where to where a copy inside the GS memory goes.
static inline void setCopy(Packet &p, int sbp, int sbw, int spsm, int dbp, int dbw, int dpsm)
{
    p.setReg(0x50, (long)(sbp | (sbw << 16) | (spsm << 24)) | ((long)dbp << 32) | ((long)dbw << 48) | ((long)dpsm << 56));
}

// Builds the packet that copies the screen back in tiles of 64 by 64: once as it is, once half a pixel on for the alpha blending.
void makeSamplePacket(bool full)
{
    Packet pk(copyScreen);
    openCnt(pk);
    pk.openGif(0, 1);
    pk.setReg(0x45, 0);
    copyScreenFrame = pk.cur;
    pk.setReg(0x4C, 0x010A0000);
    if (full)
        setScissors(pk, 0, 0, 639, 447);
    else
        setScissors(pk, 0, 0, 639, 223);
    pk.setReg(0x18, 0x6C00 | (0x7900UL << 32));
    pk.setReg(0x14, 0x61);
    pk.setReg(0x47, 0x31001);
    copyScreenColor = pk.cur;
    pk.setColor(0x80808080);
    pk.setReg(0, 0x156);
    copyScreenAlpha = (unsigned char *)pk.cur + 4;
    pk.setReg(0x42, 0x64 | (0x80UL << 32));
    pk.setReg(0x3F, 0);
    setTex(pk, 6, engineDrawBufferStartAddress >> 8, 20, 2, 10, 10, 0, 2, 0, 0, 0, 1);
    for (int y = 0; y < 448; y += 64) {
        for (int x = 0; x < 640; x += 64) {
            int x2 = x + 64;
            int y2 = y + 64;
            int u = x * 16 + 16;
            int v = y * 16 + 16;
            int u2 = x2 * 16 + 16;
            int v2 = y2 * 16 + 16;
            if (full) {
                pk.setUV(u, v);
                setScreenXY(pk, x * 8, y * 16);
                pk.setUV(u2, v2);
                setScreenXY(pk, x2 * 8, y2 * 16);
            } else {
                pk.setUV(u, v);
                setScreenXY(pk, x * 8, y * 8);
                pk.setUV(u2, v2);
                setScreenXY(pk, x2 * 8, y2 * 8);
            }
        }
    }
    setTex(pk, 6, (engineDrawBufferStartAddress >> 8) + 320, 20, 2, 10, 10, 0, 2, 0, 0, 0, 1);
    for (int y = 0; y < 448; y += 64) {
        for (int x = 0; x < 640; x += 64) {
            int x2 = x + 64;
            int y2 = y + 64;
            int u = x * 16 + 16;
            int v = y * 16 + 16;
            int u2 = x2 * 16 + 16;
            int v2 = y2 * 16 + 16;
            if (full) {
                pk.setUV(u, v);
                setScreenXY(pk, x * 8 + 320 * 16, y * 16);
                pk.setUV(u2, v2);
                setScreenXY(pk, x2 * 8 + 320 * 16, y2 * 16);
            } else {
                pk.setUV(u, v);
                setScreenXY(pk, x * 8 + 320 * 16, y * 8);
                pk.setUV(u2, v2);
                setScreenXY(pk, x2 * 8 + 320 * 16, y2 * 8);
            }
        }
    }
    pk.setReg(0x45, 1);
    pk.setReg(0x44, 0x3131757531317575);
    pk.closeGif();
    pk.closeDma();
    FlushCache(0);
}

extern int dispEnv[];
extern unsigned long zwritesOn;
extern unsigned long zwritesOff;
extern int engineEnvTexAddress;
extern char packetBuffer[];             // two display lists of 0x445C0 bytes, drawn alternately

// FRAME and ZBUF: a buffer in the GS memory (`fbp`, `zbp` count in pages of 8 KB), its width in 64 pixels, its format and the bits not written.
static inline void setFrame(Packet &p, int reg, int fbp, int fbw, int psm, int mask)
{
    p.setReg(reg, (long)fbp | ((long)fbw << 16) | ((long)psm << 24) | ((long)mask << 32));
}
static inline void setZbuf(Packet &p, int reg, int zbp, int psm, int mask) { p.setReg(reg, (long)zbp | ((long)psm << 24) | ((long)mask << 32)); }

// Sets the GS up for the second drawing context (the environment map) and builds the sample packet.
void initSupersample(void)
{
    int zpage = (engineDrawBufferStartAddress >> 13) + 140;
    zwritesOff = zpage | 0x02000000 | (1UL << 32);
    char *buffer = packetBuffer;
    Packet pk(buffer);
    dispEnv[4] &= ~0x1FF;
    openCnt(pk);
    pk.openGif(0, 1);
    setFrame(pk, 0x4D, engineDrawBufferStartAddress >> 13, 20, 2, 0);
    setZbuf(pk, 0x4F, zpage, 2, 0);
    setScissors(pk, 0, 0, 1279, 447);
    pk.setReg(0x19, 0x5800 | (0x7200UL << 32));
    pk.setReg(0x43, 0x2A);
    pk.setReg(0x48, 0x50013);
    setTex(pk, 7, engineEnvTexAddress >> 8, 2, 0, 7, 7, 0, 0, 0, 0, 0, 1);
    pk.setReg(0x15, 0x61);
    pk.setReg(9, 0);
    zwritesOn = zpage | 0x02000000;
    pk.closeGif();
    pk.closeDma();
    FlushCache(0);
    sceDmaSend(dmaGif_00486A3C, buffer);
    sceGsSyncPath(0, 0);
    makeSamplePacket(fullFrameMode);
}

extern char frameStatePacket[];
extern int engineYOffset;
extern int engineScreenSlide;
extern int engineScissory1;
extern int engineScissory2;

// Opens a frame: the draw buffer, its scissor and offsets; with a colour the screen is cleared in strips of 64 pixels.
void frameStartPacket(unsigned int color, bool noSlide, int field)
{
    Packet pk((void *)UNCACHED(frameStatePacket));
    openCnt(pk);
    pk.openGif(0, 1);
    int page = engineDrawBufferStartAddress >> 13;
    long z = (page + 140) | 0x02000000;
    pk.setReg(0x4C, page | 0x02140000);
    pk.setReg(0x4E, z);
    setScissors(pk, 0, 0, 1279, 447);
    setOffsets(pk, 0x5800, engineYOffset);
    int top = field ? 0x7208 : 0x7200;
#ifdef FAYDARK_PC
    extern void (*drawingShown)(int fresh, int red, int green, int blue, bool black);
    if (drawingShown)           // half a line down in every second picture is for televisions: here it would shake
        top = 0x7200;
#endif
    engineYOffset = top;
    if (!noSlide)
        engineYOffset = top + (engineScreenSlide << 4);
    pk.setReg(0x45, 1);
    pk.setReg(0x49, 0);
    pk.setReg(0x46, 1);
    pk.setReg(0x1A, 1);
    if (color) {
        pk.setColor(color);
        pk.setReg(0x47, 0x387F4);
        pk.setReg(0, 6);
        for (int x = 0; x < 1280; x += 64) {
            setXYZ(pk, (x + 1408) << 4, 0x7200, 0);
            setXYZ(pk, (x + 1472) << 4, (engineScreenSlide + 2272) << 4, 0);
        }
    }
    if (!noSlide) {
        pk.scissor(0, engineScissory1, 1279, engineScissory2);
        pk.scissor2(0, engineScissory1, 1279, engineScissory2);
    }
    pk.closeGif();
    pk.closeDma();
    sceDmaSend(dmaGif_00486A3C, frameStatePacket);
    sceGsSyncPath(0, 0);
}

static inline int lesser255(int v) { return v < 256 ? v : 255; }
extern int compositeAlpha;
extern int compositeR;
extern int compositeG;
extern int compositeB;
extern float engineBrightnessCorrection;

// Copies the finished frame to a display buffer, blended with the frame before by compositeAlpha and tinted by the composite colour, both of which move
// back to 0x80.
#ifdef FAYDARK_PC
extern void (*drawingShown)(int fresh, int red, int green, int blue, bool black);
#endif
void doSuperSample(int second, int full, bool plain)
{
    static int madePacket = -1;
    if (full != madePacket) {
        madePacket = full;
        makeSamplePacket(full != 0);
    }
    int alpha = plain ? 128 : compositeAlpha;
    int r = plain ? 128 : compositeR;
    int g = plain ? 128 : compositeG;
    int b = plain ? 128 : compositeB;
#ifdef FAYDARK_PC
    if (trippleBufferMode && alpha < 128 && !drawingShown) {
#else
    if (trippleBufferMode && alpha < 128) {
#endif
        Packet pk((void *)UNCACHED(frameStatePacket));
        openCnt(pk);
        pk.openGif(0, 1);
        setCopy(pk, (second ? displayBuffer1StartAddress : displayBuffer2StartAddress) >> 8, 10, 0,
                (!second ? displayBuffer1StartAddress : displayBuffer2StartAddress) >> 8, 10, 0);
        pk.setReg(0x51, 0);
        pk.setReg(0x52, 640 | (224UL << 32));
        pk.setReg(0x53, 2);
        pk.closeGif();
        pk.closeDma();
        sceDmaSend(dmaGif_00486A3C, frameStatePacket);
        sceGsSyncPath(0, 0);
    }
    int a = alpha < 129 ? alpha : 128;
    *copyScreenAlpha = a < 0 ? 0 : a;
    float bright = engineBrightnessCorrection;
    compositeAlpha += 3;
    if (bright < 0.2f)
        bright = 0.2f;
    int ir = lesser255((int)(r * bright * 2.0f));
    ir = ir < 0 ? 0 : ir;
    int ig = lesser255((int)(g * bright * 2.0f));
    ig = ig < 0 ? 0 : ig;
    int ib = lesser255((int)(b * bright * 2.0f));
    ib = ib < 0 ? 0 : ib;
    *copyScreenColor = ir | (ig << 8) | (ib << 16);
    if (compositeR >= 133)
        compositeR -= 4;
    else if (compositeR < 124)
        compositeR += 4;
    else
        compositeR = 128;
    if (compositeG >= 133)
        compositeG -= 4;
    else if (compositeG < 124)
        compositeG += 4;
    else
        compositeG = 128;
    if (compositeB >= 133)
        compositeB -= 4;
    else if (compositeB < 124)
        compositeB += 4;
    else
        compositeB = 128;
    if (second)
        *copyScreenFrame = (displayBuffer2StartAddress >> 13) | 0xA0000;
    else
        *copyScreenFrame = (displayBuffer1StartAddress >> 13) | 0xA0000;
    FlushCache(0);
#ifdef FAYDARK_PC
    if (drawingShown) {         // a renderer that shows the picture itself (port/platform/drawing.h)
        drawingShown(*copyScreenAlpha, ir, ig, ib, engineDisplayDisable != 0);
        return;
    }
#endif
    sceDmaSend(dmaGif_00486A3C, copyScreen);
    sceGsSyncPath(0, 0);
}

void _engineCheckStack(const char *file, int line);
extern unsigned char D_1FC0000[];       // the stack area (0x1FC0000), filled with 0xA5 at start
extern const char D_00464328[];         // "stack error!  %s:%d\n"
extern const char D_00464268[];         // "engine.cc"
void initSupersample(void);
extern "C" struct sceDmaChan *sceDmaGetChan(int ch);
extern "C" int sceDmaSendN(struct sceDmaChan *chan, void *addr, unsigned short qwc);

// Uploads a texture of the engine's lump into the GS memory at the environment map's address. The `sync` waits for the write to memory
// before the DMA reads it (tools/fakematch_exceptions.txt).
void engineLoadEnvTex(_texture *tex)
{
    sceDmaChan *chan = sceDmaGetChan(2);
    char *data = (char *)tex->tableAt;
#ifdef FAYDARK_PC
    *(short *)(data + 0x14) = engineEnvTexAddress >> 8;
#else
    *(short *)(((uptrint)data | 0x20000000) + 0x14) = engineEnvTexAddress >> 8;
    asm volatile("sync");
#endif
    sceDmaSendN(chan, data, tex->size6);
    sceGsSyncPath(0, 0);
}

extern int vblankHID;                   // the handler id of the vertical blank interrupt
extern const char D_004643E8[];         // "cdrom0:\\SLUS_205.65;1"
extern "C" int DisableIntc(int cause);
extern "C" int RemoveIntcHandler(int cause, int id);
extern "C" void sceSifExitCmd(void);
extern "C" int LoadExecPS2(const char *file, int argc, char **argv);
extern "C" int AddIntcHandler(int cause, int (*handler)(int), int next);
extern "C" int EnableIntc(int cause);
extern "C" int GetThreadId(void);
extern "C" int ChangeThreadPriority(int id, int prio);
extern char D_00464238[];               // "engine.lmp"
extern char D_00464248[];               // "shadowblob.tex"
extern int engineShadowTexAddress;
void drawRestoreInterrupts(void);
void initVIF(void);

// (With a `sync` before the DMA, like engineLoadEnvTex.) Puts the vblank interrupt, the DMA and the GS shadow texture
// back after a module reload.
void engineRestore(void)
{
    vblankHID = AddIntcHandler(2, vblankHandler, 0);
    EnableIntc(2);
    ChangeThreadPriority(GetThreadId(), 10);
    drawRestoreInterrupts();
    // PC64: the EE's timers
    *(volatile int *)DEVICE(0x10000010) = 0x82;
    *(volatile int *)DEVICE(0x10000000) = 0;
    *(volatile int *)DEVICE(0x10000810) = 0x9F;
    _texture *tex = (_texture *)lumpFindResource(D_00464238, D_00464248);
    char *data = (char *)tex->tableAt;
#ifdef FAYDARK_PC
    *(short *)(data + 0x14) = engineShadowTexAddress >> 8;
#else
    *(short *)(((uptrint)data | 0x20000000) + 0x14) = engineShadowTexAddress >> 8;
    asm volatile("sync");
#endif
    sceDmaSendN(dmaGif_00486A3C, data, tex->size6);
    initSupersample();
    initVIF();
    padInit();
}
extern "C" int CreateSema(void *param);
extern "C" int sceGsResetGraph(int mode, int inter, int omode, int ffmode);
extern "C" void sceGsSetDefDispEnv(void *env, int psm, int w, int h, int dx, int dy);
extern "C" void sceGsPutDispEnv(void *env);
extern "C" int sceGsResetPath(void);
extern "C" int sceDmaReset(int mode);
extern "C" unsigned int sceSifQueryTotalFreeMemSize(void);
extern "C" void *__wrap_malloc(unsigned int size);
extern "C" int sscanf(const char *s, const char *fmt, ...);
extern "C" double strtod(const char *s, char **end);
extern "C" void *memset(void *dst, int c, __SIZE_TYPE__ n);
extern char D_00464258[];
struct Font;
extern Font *defaultFont;
extern _texture *haloTexture1;
extern char D_00464278[];
extern char D_00464290[];
extern char D_004642A8[];
extern char D_004642C0[];
extern char D_004642D8[];
extern char D_004642E8[];
extern char D_004642F8[];
extern char D_00464308[];
extern char D_8EC91C[];
extern ptrint memAllocPtr;
extern int memAllocSize;
extern int textureBufferStartAddress_00486A34;
extern _texture ntsc_legallineTex;
extern _texture ntsc_legallinebottomTex;
void memInit(void *start, int size);
void emathInit(void);
void textureAllocateCacheBuffer(void);
void textureInit(int start, int size);
void drawInit(void);
void blockAllocInit(void);
void listInit(void);
void soundInit(float volume);
void scriptInit(void);
void animInit(void);
void objectInit(void);
void worldInit(void);
void floorInit(void);
void P_Init(void);
void lightInit(void);
void lumpLock(int bytes);

extern unsigned int eRandState;
extern const char D_00484448[];         // "a%d%f\n"
extern const char D_00484450[];         // ".1"
extern const char D_00484458[];         // "%lf"
extern const char D_00484460[];         // "1.0004"
extern "C" unsigned int sceSifQueryMaxFreeMemSize(void);
void padInit(void);

// The cycle counter of the CPU.
static inline unsigned cycleCount()
{
    unsigned n;
#ifdef FAYDARK_PC
    n = 0;                      // PC64: only seeds the random numbers
#else
    asm volatile("mfc0 %0,$9" : "=r"(n));
#endif
    return n;
}

static inline int createSema()
{
    SemaParam p;
    p.maxCount = 0x7FFFFC17;
    p.initCount = 0;
    return CreateSema(&p);
}

// Puts one of the two pictures of the legal notice (they are part of the program) into the first display buffer.
static inline void showNotice(_texture *tex, int offset)
{
    sceDmaChan *chan = sceDmaGetChan(2);
    textureInitTexture(tex);    // PC64: the pictures have to lie in the game's memory
    char *data = (char *)tex->tableAt;
#ifdef FAYDARK_PC
    *(short *)(data + 0x14) = (displayBuffer1StartAddress + offset) / 256;
#else
    *(short *)(((uptrint)data | 0x20000000) + 0x14) = (displayBuffer1StartAddress + offset) / 256;
    asm volatile("sync");
#endif
    sceDmaSendN(chan, data, tex->size6);
    sceGsSyncPath(0, 0);
}
#ifndef FAYDARK_PC
static inline void setHardware(int address, int value) { *(volatile int *)address = value; }
#else
static inline void setHardware(int address, int value) {}    // PC64: a register of the PS2
#endif

static inline void printIopMemory(const char *const text) { scePrintf(text, sceSifQueryMaxFreeMemSize() >> 10, sceSifQueryTotalFreeMemSize() >> 10); }

// Starts the engine: marks the unused part of the stack, sets the display up and shows the legal notice, takes the memory for the heap, starts the
// IOP and every part of the game's engine, and loads the engine's own textures and font.
void engineInit(float volume)
{
    GS_PRIV(0) = 0;
    eRandState = cycleCount();
#ifndef FAYDARK_PC
    unsigned stack = (uptrint)D_1FC0000;
#endif
    bool small = false;
#ifdef FAYDARK_PC
    // PC64: the stack is not marked, it is not at the end of the PS2's memory
#else
    if (stack < 0x2000000)
        small = true;
    if (small) {
        int size = 0x2000000 - stack;
        scePrintf(D_00464258, size);
        for (int i = 0x1400; i <= size; i++)
            *(char *)(0x2000000 - i) = 0xA5;
    } else {
        int size = 0x8000000 - stack;
        scePrintf(D_00464258, size);
        for (int i = 0x1400; i <= size; i++)
            *(char *)(0x8000000 - i) = 0xA5;
    }
#endif
    ChangeThreadPriority(GetThreadId(), 10);
    vblankSemaphore = createSema();
    vblankSemaphore2 = createSema();
    int address = 0;
    engineDrawBufferStartAddress = address;
    address += 1280 * 448 * 4;
    displayBuffer1StartAddress = address;
    address += 640 * 224 * 4;
    displayBuffer2StartAddress = address;
    address += 640 * 224 * 4;
    engineEnvTexAddress = address;
    address += 0x10000;
    engineShadowTexAddress = address;
    address += 0x1000;
    textureBufferStartAddress_00486A34 = address;
    sceGsResetGraph(0, 1, 2, 1);
    vblankHID = AddIntcHandler(2, vblankHandler, 0);
    EnableIntc(2);
    engineSyncVBlank();
    GS_PRIV(0) = 0;
    engineSyncVBlank();
    showNotice(&ntsc_legallineTex, 0);
    showNotice(&ntsc_legallinebottomTex, 640 * 224 * 4);
    GS_PRIV(0x90) = 0x1400;
    sceGsSetDefDispEnv(dispEnv, 0, 640, 224, 0, 0);
    sceGsPutDispEnv(dispEnv);
    engineSyncVBlank();
    engineSyncVBlank();
    engineSyncVBlank();
    GS_PRIV(0) = 2;
    GS_PRIV(0x20) = 1;
    GS_PRIV(0x70) = (displayBuffer1StartAddress >> 13) | 0x1400 | (1UL << 43);
    GS_PRIV(0x90) = (displayBuffer1StartAddress >> 13) | 0x1400;
    GS_PRIV(0x80) = 0x1BE9FF0183227C;
    GS_PRIV(0xA0) = 0x1BE9FF0183227C;
    engineDisplayDisable = 0;
    char text[256];
    double number;
    sprintf(text, D_00484448, 1, 0.1f);
    sscanf(D_00484450, D_00484458, &number);
    strtod(D_00484460, 0);
#ifdef FAYDARK_PC
    extern char gameHeap[];             // port/platform/system.cpp
    extern int gameHeapSize;
    int heap = gameHeapSize;
    char *start = gameHeap;
#else
    int heap = (small ? 0x2000000 : 0x5A00000) - (ptrint)D_8EC91C;
    heap -= 0x4F000;
    char *start = (char *)__wrap_malloc(heap - 0x1000);
#endif
    int size = heap - 0x1400;
    memAllocSize = size;
    memAllocPtr = (ptrint)start;
    memset(start + size, 0xA5, 0x400);
    memInit((void *)memAllocPtr, memAllocSize);
    _engineCheckStack(D_00464268, 0x433);
    FlushCache(0);
    initSif();
    padInit();
    printIopMemory(D_00464278);
    cdInit();
    printIopMemory(D_00464290);
    sceGsResetPath();
    sceDmaReset(1);
    
    dmaGif_00486A3C = sceDmaGetChan(2);
    dmaGif_00486A3C->chcr &= ~0x40;
    dmaVif0_00486A40 = sceDmaGetChan(0);
    dmaVif0_00486A40->chcr |= 0x40;
    FlushCache(0);
    dmaVif1_00486A44 = sceDmaGetChan(1);
    dmaVif1_00486A44->chcr |= 0x40;
    FlushCache(0);
    setHardware(0x1000E020, 256);
    initVIF();
    // PC64: the EE's timers
    *(volatile int *)DEVICE(0x10000010) = 0x82;
    *(volatile int *)DEVICE(0x10000000) = 0;
    *(volatile int *)DEVICE(0x10000810) = 0x9F;
    emathInit();
    textureAllocateCacheBuffer();
    textureInit(textureBufferStartAddress_00486A34, 0x400000 - textureBufferStartAddress_00486A34);
    drawInit();
    blockAllocInit();
    listInit();
    printIopMemory(D_004642A8);
    soundInit(volume);
    printIopMemory(D_004642C0);
    scriptInit();
    animInit();
    objectInit();
    worldInit();
    floorInit();
    initSupersample();
    lumpLoad(D_00464238);
    lumpLoad(D_004642D8);
    defaultFont = (Font *)lumpFindResource(D_004642D8, D_004642E8);
    lumpLock(100000);
    _texture *blob = (_texture *)lumpFindResource(D_00464238, D_00464248);
    char *data = (char *)blob->tableAt;
#ifdef FAYDARK_PC
    *(short *)(data + 0x14) = engineShadowTexAddress >> 8;
#else
    *(short *)(((uptrint)data | 0x20000000) + 0x14) = engineShadowTexAddress >> 8;
    asm volatile("sync");
#endif
    sceDmaSendN(dmaGif_00486A3C, data, blob->size6);
    haloTexture1 = (_texture *)lumpFindResource(D_00464238, D_004642F8);
    P_Init();
    lightInit();
    engineCurrentLevelName[0] = 0;
    engineSyncVBlank();
    sceDmaSync(dmaGif_00486A3C, 0, 0);
    FlushCache(0);
    printIopMemory(D_00464308);
}

extern int drawFrameNm;
extern unsigned long long *gstart;      // start and fill pointer of the frame's display list
extern unsigned long long *glistp;
void lightVU0StoppedProcessing(void);
void frameStartPacket(unsigned int color, bool noSlide, int field);
void drawStart(void);

// Starts a frame: the VU0 is told to stop, the frame's packet is built, and the display list of this frame (one of two
// buffers) is made current; the field to draw is the vblank's unless the full frame mode is on.
void engineFrameStart(unsigned int a, bool b)
{
    lightVU0StoppedProcessing();
    frameStartPacket(a, b, draw.field);
    FlushCache(0);
    drawStart();
    draw.started = 1;
    if (draw.drawing) {
        draw.lastField = draw.field;
        draw.lastFull = draw.full;
    } else {
        draw.lastField = 0;
        draw.lastFull = 0;
    }
    draw.drawing = 0;
    gstart = glistp = (unsigned long long *)UNCACHED(packetBuffer + (drawFrameNm & 1) * 0x445C0);
    draw.drawing = 1;
    draw.field = fullFrameMode ? 0 : (char)vblankField;
    draw.full = fullFrameMode;
}

// Checks that the first 0x1400 bytes of the stack area still hold the 0xA5 fill; crashes on purpose when they don't.
void _engineCheckStack(const char *file, int line)
{
#ifndef FAYDARK_PC               // PC64: the stack is not marked (engineInit)
    unsigned char *stack = D_1FC0000;
    for (int i = 0; i < 0x1400; i++) {
        if (stack[i] != 0xA5) {
            scePrintf(D_00464328, file, line);
            *(int *)0 = 0;
        }
    }
#endif
}

extern char powerOffMode;
extern char coreLoadingScreenRunning;
extern "C" int PollSema(int sema);
extern "C" int DIntr(void);
extern "C" int EIntr(void);
void drawWaitFinished(void);
void texturePackDown(void);
void engineSetVideoMode(bool full);

// Ends a frame: waits for the GS, counts the frame, switches the video mode between half and full frame when the frame
// time stays short or long, publishes this frame's entry for the vblank handler and hands the finished frame to doSuperSample
// (with the power off, waits on the vblank forever).
void engineFrameEnd(bool b)
{
    static int switchToHalfCounter;
    static int switchTo30Counter;
    if (!coreLoadingScreenRunning)
        _engineCheckStack(D_00464268, 0x4DD);
    drawWaitFinished();
    sceGsSyncPath(0, 0);
    drawFrameNm++;
    texturePackDown();
    int timer;
    if (fullFrameMode && (timer = *(volatile int *)DEVICE(0x10000000)) < 0x2627) {     // PC64: the EE's timer 0
        switchToHalfCounter += 0x2626 - timer;
        if (switchToHalfCounter >= 0x7273)
            engineSetVideoMode(false);
    } else {
        switchToHalfCounter = 0;
    }
    if (draw.frames[draw.shownFrame].full)
        WaitSema(vblankSemaphore);
    while (PollSema(vblankSemaphore) == vblankSemaphore)
        ;
    DIntr();
    int slot = 0;
    int waited;
    if (!draw.lastFull && !draw.frames[0].full) {
        slot = draw.frames[1].number < draw.frames[0].number;
        waited = draw.frames[slot].number == draw.shown;
    } else {
        waited = 1;
    }
    draw.frames[slot].waiting = 1;
    draw.frames[slot].full = draw.lastFull;
    draw.frames[slot].field = draw.lastField;
    draw.frames[slot].number = drawFrameNm;
    if (draw.frames[slot].full)
        draw.frames[slot ? 0 : 1].number = 0;
    draw.started = 0;
    int full = draw.lastFull;
    EIntr();
    if (waited) {
        WaitSema(vblankSemaphore);
        switchTo30Counter = 0;
    } else if (switchTo30Counter++ >= 0x1F) {
        engineSetVideoMode(true);
        switchTo30Counter = 0;
    }
    if (engineDisplayDisable > 0)
        engineDisplayDisable--;
    int ticks = *(volatile int *)DEVICE(0x10000000);     // PC64: the EE's timer 0
    *(volatile int *)DEVICE(0x10000000) = 0;
    lastFrameVBlankCount_00486A38 = (unsigned)(ticks + 0x1314) / 0x2626;
    doSuperSample(slot, full, b);
    if (powerOffMode) {
        engineDisplayDisable = 0x3E8;
        for (;;)
            engineSyncVBlank();
    }
}

extern const char D_00464340[];         // "\n**** memory report\n"
extern const char D_00464358[];         // "%dk program (%dk text,%dk stack)\n"
extern const char D_00464380[];         // "**** total %dk\n"
extern const char D_00464390[];         // "**** %dk left\n"
extern const char D_004643A0[];         // "**** %dk sound ram left\n\n"
extern const char D_004643C0[];         // "**** iop biggest free block=%dk\n"
extern char _start[];                   // the program's first byte
extern char D_8EC91C[];                 // the end of its data
int lumpMemoryReport(void);
void memListNonLumpAllocations(void);
int memTotalAllocations(void);
int soundGetFreeRam(void);
extern "C" unsigned int sceSifQueryMaxFreeMemSize(void);

// Prints how the 32 MB are used (program, lumps, other allocations, sound and IOP memory); returns the main memory left.
int engineMemReport(void)
{
    scePrintf(D_00464340);
    int program = D_8EC91C - _start + 0x55C00;
    scePrintf(D_00464358, program >> 10, (loadVU0Program - _start) >> 10, 0x157);
    lumpMemoryReport();
    memListNonLumpAllocations();
    int allocated = memTotalAllocations();
    scePrintf(D_00464380, (program + allocated) >> 10);
    int left = (0x1F00000 - allocated) - program;
    scePrintf(D_00464390, left >> 10);
    scePrintf(D_004643A0, soundGetFreeRam() >> 10);
    scePrintf(D_004643C0, sceSifQueryMaxFreeMemSize() >> 10);
    return left;
}

extern const char D_00484480[];         // "%d"
extern const char D_00484488[];         // "%s"
extern const char D_00484490[];         // "%.2f"

// A printf for UTF-16 strings whose arguments are all floats: %d takes the float as an integer, %c as a character, %s
// as the address of an 8-bit string and %u as the address of a 16-bit one, %f prints it with two decimals; %% is a percent.
void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g, float h)
{
    float args[8] = { a, b, c, d, e, f, g, h };
    float *arg = args;
    char number[0x50];
    char text[0x100];
    char real[0x50];
    for (;;) {
        while (*fmt != '%') {
#ifdef FAYDARK_PC              // the original looks for the end only behind the character it copies, and runs past it after a conversion
            if (!*fmt) {
                *dst = 0;
                return;
            }
            *dst++ = *fmt++;
#else
            *dst++ = *fmt++;
            if (!*fmt) {
                *dst = 0;
                return;
            }
#endif
        }
        if (fmt[1] == '%')
            *dst++ = '%';
        if (fmt[1] == 'd') {
            sprintf(number, D_00484480, (int)*arg++);
            for (char *p = number; *p; p++)
                *dst++ = *p;
        }
        if (fmt[1] == 'c')
            *dst++ = (int)*arg++;
        if (fmt[1] == 's') {
#ifdef FAYDARK_PC              // a number stands for the address (TEXT_ARGUMENT)
            for (const char *p = (const char *)textOfArgument(*arg++); *p; p++)
                *dst++ = *p;
#else
            sprintf(text, D_00484488, (ptrint)*arg++);
            for (char *p = text; *p; p++)
                *dst++ = *p;
#endif
        }
        if (fmt[1] == 'u') {
#ifdef FAYDARK_PC
            const unsigned short *s = (const unsigned short *)textOfArgument(*arg++);
#else
            unsigned short *s = (unsigned short *)(ptrint)*arg++;
#endif
            while (*s)
                *dst++ = *s++;
        }
        if (fmt[1] == 'f') {
            sprintf(real, D_00484490, (double)*arg++);
            for (char *p = real; *p; p++)
                *dst++ = *p;
        }
        fmt += 2;
    }
}

void usprintf(unsigned short *dst, unsigned short *fmt, float a, float b, float c, float d, float e, float f, float g, float h);

// The same with an 8-bit format string.
void usprintf(unsigned short *dst, char *fmt, float a, float b, float c, float d, float e, float f, float g, float h)
{
    unsigned short wide[0x100];
    unsigned short *w = wide;
    char *p = fmt;
    while (*p)
        *w++ = (unsigned char)*p++;
    *w = 0;
    usprintf(dst, wide, a, b, c, d, e, f, g, h);
}

// Restarts the IOP side after a module reload: the pad, the power-off hook, the sound and the disc get initialised again.
void engineRebootIOP(void)
{
    scePadEnd();
    UnpreparePowerOff();
    soundSleep();
    initSif();
    soundRestore(false);
    padInit();
    cdInit();
}

// How many vertical blanks the AI steps of a frame cover: the frames the last frame took (plus a frame being dropped when
// triple buffering), between 1 and 2.

inline int atLeast(int value, int limit) { return value < limit ? limit : value; }
inline int atMost(int value, int limit) { return limit < value ? limit : value; }
inline int clampSteps(int steps) { return atMost(atLeast(steps, 1), 2); }

int engineGetAIStepCount(void)
{
    if (!trippleBufferMode)
        return clampSteps(lastFrameVBlankCount_00486A38);
    return clampSteps(nextFrameDrop + 1);
}

// A task of the engine's frame loop (0x10 bytes); the list is kept sorted by priority.
struct EngineTask {
    void (*func)(void);         // 0x00
    int priority;               // 0x04
    char *name;                 // 0x08
    int flags;                  // 0x0C: the kinds of run it takes no part in
};

extern EngineTask taskList[];
extern int nmTasks;
extern int currentTask;                 // the task being run: removing or adding a task before it keeps it in place
void enginePrintTasks(void);
extern "C" int strcmp(const char *a, const char *b);

// Adds a task by priority (lowest first); a task already in the list is left alone.
void engineAddTask(void (*func)(void), int priority, char *name, int flags)
{
    for (int i = 0; i < nmTasks; i++) {
        if (taskList[i].func == func)
            return;
    }
    int pos;
    for (pos = nmTasks; pos > 0 && priority < taskList[pos - 1].priority; pos--)
        taskList[pos] = taskList[pos - 1];
    taskList[pos].func = func;
    taskList[pos].priority = priority;
    taskList[pos].name = name;
    taskList[pos].flags = flags;
    if (!(currentTask < pos))
        currentTask++;
    nmTasks++;
    enginePrintTasks();
}

int engineTaskActive(char *name)
{
    for (int i = 0; i < nmTasks; i++) {
        if (!strcmp(taskList[i].name, name))
            return 1;
    }
    return 0;
}

void engineRemoveTask(void (*func)(void))
{
    int i;
    for (i = 0; i < nmTasks; i++) {
        if (taskList[i].func == func)
            break;
    }
    if (i == nmTasks)
        return;
    if (!(currentTask < i))
        currentTask--;
    for (; i < nmTasks - 1; i++)
        taskList[i] = taskList[i + 1];
    nmTasks--;
    enginePrintTasks();
}

// Runs the tasks that take part in this kind of run (`mask` lists the flags that exclude one). `which` picks the tasks whose
// flags share a bit with it, -1 for all of them.
void engineRunTasks(int mask, int which)
{
    for (currentTask = 0; currentTask < nmTasks; currentTask++) {
        if (!(taskList[currentTask].flags & mask) && (which == -1 || (taskList[currentTask].flags & which)))
            taskList[currentTask].func();
    }
}

// Scales the red, green and blue bytes of a packed colour by f, clamping each to 0..255; the alpha byte stays.
unsigned int colorScale(unsigned int color, float f)
{
    int r = color & 0xFF;
    int g = (color >> 8) & 0xFF;
    int b = (color >> 16) & 0xFF;
    int a = color >> 24;
    int red = (int)(r * f);
    r = red < 0 ? 0 : red;
    r = r > 255 ? 255 : r;
    int green = (int)(g * f);
    g = green < 0 ? 0 : green;
    g = g > 255 ? 255 : g;
    int blue = (int)(b * f);
    b = blue < 0 ? 0 : blue;
    b = b > 255 ? 255 : b;
    return r | (g << 8) | (b << 16) | (a << 24);
}

void soundQuiet(void);
void netFree(bool downInterface);
void drawRemoveInterrupts(void);
void texTerminateThread(void);

// Shuts the engine down and starts the game's executable again from the disc; never returns (the nops before the final
// jump-to-self are the alignment of that empty loop).
void engineReboot(void)
{
    soundQuiet();
    netFree(true);
    DisableIntc(2);
    RemoveIntcHandler(2, vblankHID);
    drawRemoveInterrupts();
    texTerminateThread();
    scePadEnd();
    UnpreparePowerOff();
    sceSifExitCmd();
    LoadExecPS2(D_004643E8, 0, 0);
    for (;;) {
    }
}

