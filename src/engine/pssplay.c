// The film player. Built with -finline-functions: small functions stand at the end of the unit in retail, and what is
// defined before playPss() is expanded in it.
// A film from the disc, its picture and sound taken apart by the MPEG library, shown until it ends or somebody stops it.

// Numbers that can hold an address, as in ptrint.h, which is for C++.
#ifndef FAYDARK_PC
typedef int ptrint;
typedef unsigned int uptrint;
#else
typedef __INTPTR_TYPE__ ptrint;
typedef __UINTPTR_TYPE__ uptrint;
#endif

typedef unsigned long u_long;

struct sceMpeg {
    int width;                  // 0x00
    int height;                 // 0x04
    int frameCount;             // 0x08
    int unknown0C[15];
};

struct AudioDec;

// The places in memory for the pieces of the player.
struct PssWork {
    unsigned char *mpeg;        // 0x00
    int mpegSize;               // 0x04
    void *picture;              // 0x08
    uptrint tags;               // 0x0C: for the transfer of a picture, one set for each half frame
    unsigned char *demux;       // 0x10
    int demuxSize;              // 0x14
    unsigned char *sound;       // 0x18
    int soundSize;              // 0x1C
    ptrint iopBuffer;           // 0x20
    int iopBufferSize;          // 0x24
    unsigned char *zeros;       // 0x28
    ptrint iopZeros;            // 0x2C
};

struct sceMpegCbData {
    int type;
    char *errMessage;           // 0x04
};

struct sceMpegCbDataStr {
    int type;
    int unknown4;
    unsigned char *data;        // 0x08
    unsigned int len;           // 0x0C
};

struct sceGsDispEnv {
    u_long pmode;
    u_long smode2;
    struct {
        unsigned int base : 9;
        unsigned int width : 6;
        unsigned int format : 5;
        unsigned int pad20 : 12;
        unsigned int x : 11;
        unsigned int y : 11;
        unsigned int pad54 : 10;
    } dispfb;                   // 0x10
    u_long display;
    u_long bgcolor;
};

// PC64: registers of the PS2: its timer, the picture's place on the screen, the way to the MPEG unit
#define T1_COUNT ((volatile unsigned int *)0x10000800)
#define T1_MODE ((volatile unsigned int *)0x10000810)
#define GS_PMODE ((volatile u_long *)0x12000000)
#define GS_DISPFB1 ((volatile u_long *)0x12000070)
#define GS_DISPLAY1 ((volatile u_long *)0x12000080)
#define GS_DISPFB2 ((volatile u_long *)0x12000090)
#define GS_DISPLAY2 ((volatile u_long *)0x120000A0)
#define GS_EXTBUF ((volatile u_long *)0x120000D0)
#define D4_CHCR ((volatile unsigned int *)0x1000B400)
#define D4_MADR ((volatile unsigned int *)0x1000B410)
#define D4_QWC ((volatile unsigned int *)0x1000B420)

// The same memory past the cache.
#ifndef FAYDARK_PC
#define UNCACHED(p) (((unsigned int)(p) & 0x0FFFFFFF) | 0x20000000)
#else
#define UNCACHED(p) (p)
#endif

#define MUX_SIZE 0x4000
#define TAGS_SIZE 0x1A500

extern int isStarted;
extern struct AudioDec audioDec;
extern int (*fileRead)(void *, int);
extern int bgDuration;
extern unsigned char muxBuff[MUX_SIZE];
extern int muxBuffFullness;
extern uptrint path3tag;
extern unsigned char *demuxBuff;
extern int demuxBuffSize;
extern unsigned char *demuxBuffPast;
extern unsigned char *demuxBuffPresent;
extern unsigned char *demuxBuffFuture;
extern struct sceMpeg sMp;

int printf(const char *format, ...);
void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);
int sceGsSyncV(int mode);
int sceGsSyncPath(int mode, unsigned short timeout);
void sceGsResetGraph(short mode, short interlaced, short system, short field);
void sceGsResetPath();
void sceGsSetDefDispEnv(struct sceGsDispEnv *env, short format, short width, short height, short x, short y);
void sceGsPutDispEnv(struct sceGsDispEnv *env);
int sceMpegInit();
int sceMpegCreate(struct sceMpeg *mpeg, unsigned char *work, int size);
int sceMpegReset(struct sceMpeg *mpeg);
int sceMpegDelete(struct sceMpeg *mpeg);
int sceMpegIsEnd(struct sceMpeg *mpeg);
int sceMpegGetPicture(struct sceMpeg *mpeg, void *picture, int size);
int sceMpegDemuxPss(struct sceMpeg *mpeg, unsigned char *from, int size);
void *sceMpegAddCallback(struct sceMpeg *mpeg, int type, int (*callback)(struct sceMpeg *, struct sceMpegCbData *, void *), void *data);
void *sceMpegAddStrCallback(struct sceMpeg *mpeg, int type, int channel, int (*callback)(struct sceMpeg *, struct sceMpegCbDataStr *, void *), void *data);
int sceSdRemoteInit();
int sceSdRemote(int wait, int command, ...);
void setLoadImageTags(uptrint tags, void *image, int x, int y, int width, int height);
void setLoadImageTagsTile(uptrint tags, void *image, int x, int y, int width, int height);
void loadImage(uptrint tags);
int audioDecCreate(struct AudioDec *decoder, unsigned char *data, int size, ptrint iopBuffer, int iopBufferSize, unsigned char *zeros, ptrint iopZeros, int zerosSize);
void audioDecBeginPut(struct AudioDec *decoder, unsigned char **first, int *firstSize, unsigned char **second, int *secondSize);
void audioDecEndPut(struct AudioDec *decoder, int size);
int audioDecIsPreset(struct AudioDec *decoder);
void audioDecStart(struct AudioDec *decoder);
void audioDecReset(struct AudioDec *decoder);
int audioDecSendToIOP(struct AudioDec *decoder);

int videoCallback(struct sceMpeg *mpeg, struct sceMpegCbDataStr *string, void *data);
int nodataCallback(struct sceMpeg *mpeg, struct sceMpegCbData *what, void *data);
int audioCallback(struct sceMpeg *mpeg, struct sceMpegCbDataStr *string, void *data);
int backgroundCallback(struct sceMpeg *mpeg, struct sceMpegCbData *what, void *data);
int errorCallback(struct sceMpeg *mpeg, struct sceMpegCbData *what, void *data);
int fillBuff(struct sceMpeg *mpeg, int wait);
int clearBackground(unsigned int color);

void playPssInit(int (*read)(void *, int), struct PssWork *work)
{
    path3tag = work->tags;
    sceSdRemoteInit();
    sceSdRemote(1, 0x8000, 0);
    audioDecCreate(&audioDec, work->sound, work->soundSize, work->iopBuffer, work->iopBufferSize, work->zeros, work->iopZeros, 0x800);
    isStarted = 0;
    clearBackground(0x80404040);
    sceMpegCreate(&sMp, work->mpeg, work->mpegSize);
    sceMpegAddStrCallback(&sMp, 0, 0, videoCallback, 0);
    sceMpegAddStrCallback(&sMp, 2, 0, audioCallback, 0);
    sceMpegAddCallback(&sMp, 1, nodataCallback, 0);
    sceMpegAddCallback(&sMp, 4, backgroundCallback, 0);
    sceMpegAddCallback(&sMp, 0, errorCallback, 0);
    muxBuffFullness = 0;
    demuxBuff = work->demux;
    demuxBuffSize = work->demuxSize;
    demuxBuffPast = demuxBuff + 16;
    demuxBuffPresent = demuxBuff;
    demuxBuffFuture = demuxBuff + 16;
    fileRead = read;
    while (fillBuff(&sMp, 1))
        ;
}

// The picture data of the film goes into a ring.
int videoCallback(struct sceMpeg *mpeg, struct sceMpegCbDataStr *string, void *data)
{
    int rest;
    int room = demuxBuffPresent - demuxBuffPast;
    if (room < 0)
        room += demuxBuffSize;
    if (room == 0 && demuxBuffPresent == demuxBuffFuture)
        room = demuxBuffSize;
    if (room < string->len)
        return 0;
    rest = demuxBuffPast - demuxBuff + string->len - demuxBuffSize;
    if (rest > 0) {
        memcpy((void *)UNCACHED(demuxBuffPast), string->data, string->len - rest);
        memcpy((void *)UNCACHED(demuxBuff), string->data + (string->len - rest), rest);
        demuxBuffPast = demuxBuff + rest;
    } else {
        memcpy((void *)UNCACHED(demuxBuffPast), string->data, string->len);
        demuxBuffPast += string->len;
    }
    return 1;
}

// The decoder wants more: the next piece of the ring.
int nodataCallback(struct sceMpeg *mpeg, struct sceMpegCbData *what, void *data)
{
    int size;
    int length;
    unsigned char *next;
    demuxBuffPresent = demuxBuffFuture;
    size = demuxBuffPast - demuxBuffFuture;
    if (size < 0)
        size += demuxBuffSize;
    while (size < 0x1000) {
        if (!fillBuff(mpeg, 1)) {
            printf("End of stream presumed\n");
            size += 15;
            break;
        }
        size = demuxBuffPast - demuxBuffFuture;
        if (size < 0)
            size += demuxBuffSize;
    }
    length = size & ~15;
    if (length > 0x1000)
        length = 0x1000;
    next = demuxBuffPresent + length;
    if (next > demuxBuff + demuxBuffSize) {
        length = demuxBuff + demuxBuffSize - demuxBuffPresent;
        next = demuxBuffPresent + length;
    }
#ifndef FAYDARK_PC              // PC64: the transfer to the MPEG unit
    *D4_QWC = length / 16;
    *D4_MADR = (unsigned int)demuxBuffPresent;
    *D4_CHCR = 0x101;
#endif
    demuxBuffFuture = next;
    if (next >= demuxBuff + demuxBuffSize)
        demuxBuffFuture = next - demuxBuffSize;
    return 1;
}

// The sound of the film goes into the ring of the decoder, in one or two pieces.
int audioCallback(struct sceMpeg *mpeg, struct sceMpegCbDataStr *string, void *data)
{
    unsigned char *first;
    int firstSize;
    unsigned char *second;
    int secondSize;
    int rest;
    audioDecBeginPut(&audioDec, &first, &firstSize, &second, &secondSize);
    string->len -= 4;
    string->data += 4;
    rest = string->len - firstSize;
    if (firstSize + secondSize < string->len)
        return 0;
    if (rest > 0) {
        memcpy(first, string->data, string->len - rest);
        memcpy(second, string->data + (string->len - rest), rest);
    } else {
        memcpy(first, string->data, string->len);
    }
    audioDecEndPut(&audioDec, string->len);
    return 1;
}

// Something to do while the picture unit works.
int backgroundCallback(struct sceMpeg *mpeg, struct sceMpegCbData *what, void *data)
{
    unsigned int end = *T1_COUNT + bgDuration;
    while (*T1_COUNT < end)
        fillBuff(mpeg, 0);
    return 1;
}

int errorCallback(struct sceMpeg *mpeg, struct sceMpegCbData *what, void *data)
{
    printf("MPEG decoding error: '%s'\n", what->errMessage);
    while (1)
        ;
}

// Hands the next piece of the file to the library; reads on when the buffer is empty. What the library took, or 0.
inline int fillBuff(struct sceMpeg *mpeg, int wait)
{
    unsigned char *from;
    int taken;
    if (muxBuffFullness) {
        from = muxBuff + MUX_SIZE - muxBuffFullness;
    } else {
        do {
            muxBuffFullness = fileRead(muxBuff, MUX_SIZE);
            if (!muxBuffFullness && !wait)
                return 0;
        } while (!muxBuffFullness);
        from = muxBuff;
    }
    taken = sceMpegDemuxPss(mpeg, from, muxBuffFullness);
    muxBuffFullness -= taken;
    return taken;
}

// Fills the screen with black.
inline int clearBackground(unsigned int color)
{
    static unsigned int backTile[256];
    int i;
    unsigned int *tile = (unsigned int *)UNCACHED(backTile);
    for (i = 0; i < 256; i++)
        tile[i] = 0xFF000000;
    setLoadImageTagsTile(path3tag, backTile, 0, 0, 640, 896);
    loadImage(path3tag);
    return sceGsSyncPath(0, 0);
}

// The registers of the picture's place: in the memory, and on the screen.
static inline void setDispfb(volatile u_long *reg, int base, int width, int format, int x, int y)
{
    *reg = base | width << 9 | format << 15 | (u_long)x << 32 | (u_long)y << 43;
}

static inline void setDisplay(volatile u_long *reg, int x, int y, int magh, int magv, int width, int height)
{
    u_long value = (u_long)x | (u_long)y << 12 | (u_long)magh << 23 | (u_long)magv << 27;
    value |= (u_long)width << 32 | (u_long)height << 44;
    *reg = value;
}

void playPss(int (*read)(void *, int), struct PssWork *work, int (*stop)())
{
    struct sceMpeg mpeg;
    struct sceGsDispEnv env;
    int field;
    int count;
    sceGsSyncV(0);
    *GS_PMODE = 0x7F20;
    sceGsResetGraph(0, 1, 2, 0);
    sceGsResetPath();
    path3tag = work->tags;
    sceMpegInit();
    sceSdRemoteInit();
    sceSdRemote(1, 0x8000, 0);
    field = 1;
    count = 0;
    audioDecCreate(&audioDec, work->sound, work->soundSize, work->iopBuffer, work->iopBufferSize, work->zeros, work->iopZeros, 0x800);
    isStarted = 0;
    clearBackground(0x80404040);
    sceMpegCreate(&mpeg, work->mpeg, work->mpegSize);
    sceMpegAddStrCallback(&mpeg, 0, 0, videoCallback, 0);
    sceMpegAddStrCallback(&mpeg, 2, 0, audioCallback, 0);
    sceMpegAddCallback(&mpeg, 1, nodataCallback, 0);
    sceMpegAddCallback(&mpeg, 4, backgroundCallback, 0);
    sceMpegAddCallback(&mpeg, 0, errorCallback, 0);
    muxBuffFullness = 0;
    demuxBuff = work->demux;
    demuxBuffSize = work->demuxSize;
    demuxBuffPast = demuxBuff + 16;
    demuxBuffPresent = demuxBuff;
    demuxBuffFuture = demuxBuff + 16;
    fileRead = read;
    while (fillBuff(&mpeg, 1))
        ;
    sceGsSetDefDispEnv(&env, 0, 640, 448, 0, 0);
    env.dispfb.width = 10;
    sceGsPutDispEnv(&env);
    while (sceGsSyncV(0) == 1)
        ;
    for (;;) {
        if (sceMpegIsEnd(&mpeg))
            break;
        *T1_MODE = 0x83;
        *T1_COUNT = 0;
        while (sceMpegGetPicture(&mpeg, work->picture, 0x460) < 0) {
            printf("sceMpegGetPicture failed\n");
            while (1)
                ;
        }
        if (mpeg.frameCount == 0) {
            int x = (640 - mpeg.width) / 2;
            int y = (448 - mpeg.height) / 2;
            setLoadImageTags(path3tag, work->picture, x, y, mpeg.width, mpeg.height);
            setLoadImageTags(path3tag + TAGS_SIZE, work->picture, x, y + 448, mpeg.width, mpeg.height);
            bgDuration = (int)((float)mpeg.width * (float)mpeg.height * 0.000151f);
        }
        sceGsSyncPath(0, 0);
        loadImage(field ? path3tag + TAGS_SIZE : path3tag);
        audioDecSendToIOP(&audioDec);
        if (!isStarted && audioDecIsPreset(&audioDec)) {
            audioDecStart(&audioDec);
            isStarted = 1;
        }
        while (*T1_COUNT < 500)
            fillBuff(&mpeg, 0);
        while (sceGsSyncV(0) == 1)
            ;
        if (count > 6) {
            int base;
            if (field) {
                field = 0;
                env.dispfb.base = 140;
            } else {
                field = 1;
                env.dispfb.base = 0;
            }
            sceGsPutDispEnv(&env);
            if (count < 8)
                *GS_PMODE = 0x7F20;
            else
                *GS_PMODE = 0x7F23;
            base = env.dispfb.base;
            setDispfb(GS_DISPFB2, base, 10, 0, 0, 0);
            setDisplay(GS_DISPLAY2, 636, 50, 3, 0, 2559, 447);
            setDispfb(GS_DISPFB1, base, 10, 0, 0, 0);
            setDisplay(GS_DISPLAY1, 637, 51, 3, 0, 2559, 447);
            *GS_EXTBUF = 0;
        }
        count++;
        if (stop && stop())
            break;
    }
    sceGsSyncV(0);
    *GS_PMODE = 0x7F20;
    audioDecReset(&audioDec);
    sceMpegReset(&mpeg);
    sceMpegDelete(&mpeg);
}

int playPssFree()
{
    audioDecReset(&audioDec);
    sceMpegReset(&sMp);
    return sceMpegDelete(&sMp);
}
