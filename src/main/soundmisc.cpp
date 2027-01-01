// Unit main/soundFlushCommandBuffer: the small sound helpers.

extern int nextChannel;

#include "../ptrint.h"
#include "sound.h"

// Asks the IOP sound driver to switch off (0xB0).
void soundIOPDisable(void)
{
    StreamRequest s;
    sbuffin = s;
    sceSifCallRpc(gCd, 0xB0, 0, &sbuffin, 0x10, sbuff_007DD840, 0x40, 0, 0);
}

// Asks the IOP sound driver to switch on (0xC0).
void soundIOPEnable(void)
{
    StreamRequest s;
    sbuffin = s;
    sceSifCallRpc(gCd, 0xC0, 0, &sbuffin, 0x10, sbuff_007DD840, 0x40, 0, 0);
}


void soundStartDialogStream(int stream, int index, int volume);
void soundStartDialogStream(int stream, char *name, int volume);

// Starts the music stream for entry `index` (when the music volume is not off), looped and at the ducked volume.
void soundStartMusic(int index, int flags)
{
    if (soundMusicVolume < 0.05f)
        return;
    flags |= 2;
    soundSetStreamVolume(0, musicDuckAmount * soundMusicVolume * 0.46875f);
    soundStartDialogStream(0, index, flags | 0x20);
}

// The same for a music file by name.
void soundStartMusic(char *name, int flags)
{
    if (soundMusicVolume < 0.05f)
        return;
    flags |= 2;
    soundSetStreamVolume(0, musicDuckAmount * soundMusicVolume * 0.46875f);
    soundStartDialogStream(0, name, flags | 0x20);
}

// What is left of a debug listing: walks the busy channels and spins nmSounds times for each.
void soundPrintChannelInfo(void)
{
    for (int i = 0; i < 0x2B; i++) {
        if (channelInfo[i].flags & 4) {
            for (int j = 0; j < nmSounds; j++)
                ;
        }
    }
}

struct SeqSlot {                // 0x4C bytes
    void *current;
    char active;                // 0x04
    char pad05[3];
    struct Play {               // the animation that plays (runSequences)
        void *f00;              // 0x08
        void *f04;              // 0x0C
        float f08;              // 0x10
        float f0C;              // 0x14
        float f10;              // 0x18
        float f14;              // 0x1C
        int f18;                // 0x20
        unsigned short flags;   // 0x24
    } play;                     // 0x08
    void *owner;                // 0x28
    char pad2C[0x10];
    char persistent;            // 0x3C
    char pad3D[0x0F];
};

struct SequenceTable {
    SeqSlot slot[32];
};

extern SequenceTable sequence;

// Keeps a sound from being cleared: a sequence (id with 0x8000) is reset to full volume and flagged, a plain channel is flagged.
void soundMakePersistant(int id)
{
    if (id == -1)
        return;
    if (id & 0x8000) {
        id &= 0xFF;
        sequence.slot[id].persistent = 1;
        sequence.slot[id].play.f08 = 1.0f;
        sequence.slot[id].play.f10 = 1.0f;
        sequence.slot[id].play.flags = (sequence.slot[id].play.flags | 1) & 0xFFFB;
        sequence.slot[id].play.f0C = 0.0f;
        sequence.slot[id].play.f14 = 0.0f;
    } else if (id >= 0) {
        channelInfo[id].flags |= 1;
    }
}

extern float streamVolume[];
void soundUpdateAdjustments(void);

extern int koffs[2];                // the key-off and key-on bits of each core
extern int kons[2];

// Stops every sequence and channel: all the sequences go inactive, every voice is keyed off and its channel freed.
void soundStopAllSounds(void)
{
    signed char *t0, *t1;
    for (int j = 31; j >= 0; j--)
        sequence.slot[j].active = 0;
    t0 = (signed char *)channelVoiceInfo;
    for (int i = 0; i < 0x2B; i++) {
        int o = i << 1;
        int a = *(signed char *)(o + (ptrint)t0);
        int *p = &koffs[a];
        t1 = t0 + 1;
        int b = *(signed char *)(o + (ptrint)t1);
        channelInfo[i].flags = 0;
        *p |= 1 << b;
        kons[a] &= ~(1 << b);
    }
}

extern "C" int strcasecmp(const char *, const char *);

// The id registered for a sound name (compared without case), or 0 when there is none.
ptrint soundMapSound(char *name, int unused)
{
    for (int i = 0; i < nmSounds; i++) {
        if (strcasecmp(soundList[i].name, name) == 0)
            return (ptrint)soundList[i].vag;
    }
    return 0;
}

extern "C" int scePrintf(const char *, ...);
void __assert(const char *file, unsigned int line, const char *expr, int value);

// The return address register, read in assembly as retail does (tools/fakematch_exceptions.txt).
static inline int getRa()
{
    int ret;
#ifdef FAYDARK_PC
    ret = 0;                    // PC64: the caller's address, which only the messages show
#else
    asm volatile("move %0, $31" : "=r"(ret));
#endif
    return ret;
}

// Prints a sound error and fails an assert (the caller's address goes with it).
void soundError(char *msg)
{
    scePrintf("SOUND ERROR: %s\n", msg);
    __assert("sound.cc", 0x770, "0", getRa());
}

void *memAlloc(int size, char *name);
void memFree(void *p);
extern char D_004859B0[];

// Reads the effect settings of both cores from the sound chip into a scratch buffer (which is then dropped).
void soundGetAudioEffect(void)
{
    void *buf = memAlloc(0x14, D_004859B0);     // PC64: the IOP writes to the address it gets
    sceSdRemote(1, 0x8140, 0, (ptrint)buf);
    sceSdRemote(1, 0x8140, 1, (ptrint)buf);
    memFree(buf);
}

// Silences both cores' main volumes (left and right) on the sound chip.
void soundQuiet(void)
{
    sceSdRemote(1, 0x8010, 0x980, 0);
    sceSdRemote(1, 0x8010, 0xA80, 0);
    sceSdRemote(1, 0x8010, 0x981, 0);
    sceSdRemote(1, 0x8010, 0xA81, 0);
}

// The next free voice (round robin over the 0x2B channels, tried at most 0x2C times), or -1.
int findChannel(void)
{
    int i = 0;
    int n;
    do {
        if (i++ >= 0x2C)
            return -1;
        n = nextChannel + 1;
        nextChannel = n < 0x2B ? n : 0;
        n = nextChannel;
    } while (channelInfo[n].flags & 5);
    return n;
}
