// Shared types of the sound unit (main/soundFlushCommandBuffer): the streams and channels the IOP driver plays.
#ifndef SOUND_H
#define SOUND_H

// The header of a VAG sound file (Sony ADPCM); its numbers are big-endian.
struct _vagHeader {
    char magic[4];              // 0x00: "VAGp"
    int version;                // 0x04
    int reserved08;             // 0x08
    int dataSize;               // 0x0C
    int sampleRate;             // 0x10: Hz
    char pad14[0x20 - 0x14];
    int pitch;                  // 0x20: the SPU pitch at its own rate, filled in when the sound is added
    int spuAddr;                // 0x24: where its data lies in SPU2 memory
    short loops;                // 0x28
    char pad2A[2];
    int soundBytes;             // 0x2C: of ADPCM data, 28 samples to every 16 bytes
    unsigned char data[1];      // 0x30: the ADPCM blocks; bit 2 of a block's second byte marks the loop start
};

struct SoundEntry {             // 0x10 bytes: a sound that was added
    char *name;
    _vagHeader *vag;            // 0x04
    int end;                    // 0x08: the first free SPU2 address after it
    signed char lockLevel;      // 0x0C
    char pad0D[3];
};

extern SoundEntry soundList[];
extern int nmSounds;
extern int effectsBufferSize;

int convertEnd(int v);

struct dialogDir {         // 0x50 bytes, the table ends with an entry without a name
    char name[0x40];
    int start;                  // 0x40: where the voice starts in the file
    int sampleRate;             // the last three parameters of soundStartStream
    short volume;
    short lang;                 // 0x4A: 0 for the default language
    int loopStart;
};
typedef struct dialogDir DialogDirEntry;

struct StreamPart {             // 0x30 bytes
    char name[0x10];            // 0x00: the file the part streams
    int filePos, left, start, size; // 0x10
    int sampleRate;             // 0x20
    int volume, loopStart;
    int flags;                  // 0x2C
};

struct StreamSlot {             // 0x1C4 bytes: one of the streams the IOP plays
    char used;                  // 0x00: the first letter of the name of the file it plays
    char pad01[0xF];
    int filePos;                // 0x10: these five are those of the part it plays (StreamPart)
    int active;                 // 0x14
    int start;
    int bytes;
    int mask;                   // 0x20
    int pending;                // 0x24: the address of a part waiting to be continued
    int f28;                    // 0x28
    int iopBuffer;              // 0x2C: the ring in IOP memory it plays from
    int iopSize;                // 0x30
    int sampleRate;             // 0x34: loadSampleRate takes it
    int volume;                 // 0x38
    int loopStart;
    StreamPart part[8];         // 0x40
    int count;                  // 0x1C0
};

struct StreamRequest {          // sent to the IOP
    int stream;
    int addr;
    int sampleRate;
    short volume;
    short cont;
};

struct StreamPlayed {           // the reply of the IOP, 0x10 bytes per stream
    int a, b, c, played;
};

extern StreamSlot stream[];
extern char gCd[];
extern StreamPlayed sbuff_007DD840[];
extern StreamRequest sbuffin;

extern "C" int sceSifCallRpc(void *cd, int fno, int mode, void *send, int ssize, void *receive, int rsize, void *func, void *data);

struct ChannelSound {           // what a channel plays
    char pad00[0x20];
    int pitch;                  // 0x20: the SPU pitch at speed 1
};

struct ChannelInfo {            // 0x14 bytes
    ChannelSound *sound;        // 0x00
    unsigned short flags;       // 0x04: bits 1 and 4 mean the channel is in use
    short seq;                  // 0x06: the sequence it plays for
    short spin;                 // 0x08: and the generation of that sequence's handle
    char pad0A[2];
    int pitch;                  // 0x0C: restored when the game resumes
    float volume;               // 0x10
};

struct VoiceInfo {
    signed char core, voice;
};

struct BatchCommand {           // queued for the IOP, sent once per frame
    unsigned short type;
    unsigned short id;
    int value;
};

extern ChannelInfo channelInfo[];
extern VoiceInfo channelVoiceInfo[];    // the core and the voice of each channel
extern BatchCommand batchBuffer[];
extern int nmBatchCommands;

// The three kinds of command queued for the IOP; each is dropped when the buffer is full.
#ifdef SOUND_CONST_VALUE
#define COMMAND_VALUE const int
#else
#define COMMAND_VALUE int
#endif
// A voice or core parameter (sceSdSetParam).
inline void soundSetParam(int id, COMMAND_VALUE value)
{
    int n = nmBatchCommands;
    if (n < 0x200) {
        batchBuffer[n].type = 1;
        batchBuffer[n].id = id;
        batchBuffer[n].value = value;
        nmBatchCommands++;
    }
}

// Queues a voice switch such as key on or off (sceSdSetSwitch).
inline void soundSetSwitch(int id, COMMAND_VALUE value)
{
    int n = nmBatchCommands;
    if (n < 0x200) {
        batchBuffer[n].type = 2;
        batchBuffer[n].id = id;
        batchBuffer[n].value = value;
        nmBatchCommands++;
    }
}

// Queues an SPU address (sceSdSetAddr).
inline void soundSetAddr(int id, COMMAND_VALUE value)
{
    int n = nmBatchCommands;
    if (n < 0x200) {
        batchBuffer[n].type = 3;
        batchBuffer[n].id = id;
        batchBuffer[n].value = value;
        nmBatchCommands++;
    }
}

extern int kons[2];             // voices to key on, a bit each, per core
extern int koffs[2];            // voices to key off
extern int batchIopBuffer;      // IOP memory that receives the command queue

extern "C" void FlushCache(int mode);
extern "C" int sceSdTransToIOP(void *src, int dest, int size, int mode);
extern "C" int sceSdRemote(int ret, int command, ...);

extern float soundMusicVolume;
extern float musicDuckAmount;
extern float desiredMusicDuckAmount;

DialogDirEntry *soundFindGlobalDialog(char *name);
DialogDirEntry *soundFindDialog(char *name);
int getStockPitch(_vagHeader *vag);
void transferVAG(_vagHeader *vag, int addr);
void soundSetStreamVolume(int stream, float vol);
int soundGetStreamPlayStatus(int stream);
void soundPrintStream(int stream);
void soundStopSound(int id);
void soundStartStream(int stream, char *file, int flags, int start, int size, int sampleRate, int volume, int loopStart);

#endif
