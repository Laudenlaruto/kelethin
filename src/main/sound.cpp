// Unit main/soundFlushCommandBuffer: streams, channels and the command queue of the IOP sound driver.
#include "../ptrint.h"
#include "resource.h"
#define SOUND_CONST_VALUE
#include "sound.h"
#include "soundsequence.h"
#include "animationstate.h"
#include "math3d.h"

extern "C" void *memset(void *p, int c, __SIZE_TYPE__ n);
extern "C" char *strcpy(char *dest, const char *src);
extern "C" __SIZE_TYPE__ strlen(const char *s);
extern "C" int strncmp(const char *a, const char *b, __SIZE_TYPE__ n);

void pan(Point3 at, float near, float far, float *left, float *right);
void soundChangeVolume(int id, float left, float right);

extern int streamBufferSize[];      // the IOP memory each stream wants
extern int streamAllocation[];
extern float soundSfxVolume;
extern int soundStereoEnable;
extern float masterVolume;
extern unsigned int eRandState;
extern char language;


// Stops a channel, or every channel of a sequence when the handle names one.
void soundStopSound(int id)
{
    if (id == -1)
        return;
    if (id & 0x8000) {
        int n = id & 0xFF;
        int spin = (id >> 8) & 0x7F;
        if (sequence[n].id == spin)
            sequence[n].state.count = 0;
        for (int i = 0; i < 0x2B; i++) {
            if ((channelInfo[i].flags & 4) && channelInfo[i].seq == n && channelInfo[i].spin == spin)
                soundStopSound(i);
        }
    } else {
        int core = channelVoiceInfo[id].core;
        int voice = channelVoiceInfo[id].voice;
        channelInfo[id].flags = 0;
        koffs[core] |= 1 << voice;
        kons[core] &= ~(1 << voice);
    }
}

// Sets the two sides of a playing channel.
void soundChangeVolume(int id, float left, float right)
{
    if (id == -1)
        return;
    left *= soundSfxVolume;
    right *= soundSfxVolume;
    if (!soundStereoEnable)
        left = right = (left + right) * 0.5f;
    int rightRaw = (int)(right * 16383.0f);
    int leftRaw = (int)(left * 16383.0f);
    int r = LESSER(rightRaw, 0x3FFF);
    int l = LESSER(leftRaw, 0x3FFF);
    l = GREATER(l, 0);
    r = GREATER(r, 0);
    soundSetParam(channelVoiceInfo[id].core | (channelVoiceInfo[id].voice << 1), l);
    soundSetParam(channelVoiceInfo[id].core | (channelVoiceInfo[id].voice << 1) | 0x100, r);
}

// (soundStartStream is in soundstartstream.cpp)

// Turns the keyed voices into commands and sends the frame's command queue to the IOP driver.
void soundFlushCommandBuffer(void)
{
    kons[0] &= ~koffs[0];
    kons[1] &= ~koffs[1];
    for (int i = 0; i < 2; i++) {
        if (kons[i] != 0) {
            soundSetSwitch(i | 0x1500, kons[i]);
            kons[i] = 0;
        }
    }
    for (int j = 0; j < 2; j++) {
        if (koffs[j] != 0) {
            soundSetSwitch(j | 0x1600, koffs[j]);
            koffs[j] = 0;
        }
    }
    if (nmBatchCommands != 0) {
        FlushCache(0);
        sceSdTransToIOP(batchBuffer, batchIopBuffer, nmBatchCommands * sizeof(BatchCommand), 1);
        sceSdRemote(1, 0x80B0, batchIopBuffer, 0, nmBatchCommands);
        nmBatchCommands = 0;
    }
}

// Plays a music track of the global dialog table on stream 0, looped and at the ducked volume.
void soundStartGlobalMusic(char *name, int flags)
{
    flags |= 2;
    if (soundMusicVolume < 0.05f)
        return;
    int f = flags | 0x20;
    soundSetStreamVolume(0, musicDuckAmount * soundMusicVolume * 0.46875f);
    DialogDirEntry *d = soundFindGlobalDialog(name);
    if (d && d[1].start != d->start)
        soundStartStream(0, "mouth.vat", f, d->start, d[1].start - d->start, d->sampleRate, d->volume, d->loopStart);
}

// Retunes a playing channel.
void soundChangePitch(int id, float speed)
{
    if (id == -1)
        return;
    soundSetParam(channelVoiceInfo[id].core | (channelVoiceInfo[id].voice << 1) | 0x200, (int)(channelInfo[id].sound->pitch * speed));
}

// Turns the music down while a dialog plays on stream 2, and back up after it, a step per frame.
void runMusicDucking(void)
{
    float old = musicDuckAmount;
    if (soundGetStreamPlayStatus(2) & 0x20)
        desiredMusicDuckAmount = 0.20000005f;
    desiredMusicDuckAmount += 0.016666666f;
    if (desiredMusicDuckAmount > 1.0f) desiredMusicDuckAmount = 1.0f;
    if (desiredMusicDuckAmount < musicDuckAmount) {
        musicDuckAmount -= 0.01f;
        if (musicDuckAmount < desiredMusicDuckAmount) musicDuckAmount = desiredMusicDuckAmount;
    }
    if (musicDuckAmount < desiredMusicDuckAmount) {
        musicDuckAmount += 0.01f;
        if (musicDuckAmount > desiredMusicDuckAmount) musicDuckAmount = desiredMusicDuckAmount;
    }
    if (musicDuckAmount != old && (soundGetStreamPlayStatus(0) & 0x20))
        soundSetStreamVolume(0, musicDuckAmount * soundMusicVolume * 0.46875f);
}

// What the IOP driver answers to command 0x50: four numbers per stream (the fields of StreamPlayed).
struct PlayReply {
    int state[4][4];
};

// The state bits of a stream: what was asked for, or the flags of the part that plays.
int soundGetStreamPlayStatus(int id)
{
    sceSifCallRpc(gCd, 0x50, 0, &sbuffin, 0, sbuff_007DD840, 0x40, 0, 0);
    PlayReply *reply = (PlayReply *)sbuff_007DD840;
    if (reply->state[id][0] != reply->state[id][1])
        return stream[id].mask | 1;
    if (stream[id].active > 0)
        return stream[id].mask | 1;
    if (stream[id].count > 0 && !(stream[id].part[0].flags & 8))
        return stream[id].part[0].flags | 1;
    return 0;
}

// Releases the first part that waits to be continued, or sends the pending continuation to the IOP.
void soundContinueStreamRightNow(int id)
{
    StreamSlot *s = &stream[id];
    int i;
    for (i = 0; i < s->count; i++) {
        if (s->part[i].flags & 8) {
            s->part[i].flags &= ~8;
            break;
        }
    }
    if (i == 0 && s->pending) {
        StreamRequest m;
        m.stream = id;
        m.addr = s->pending;
        m.sampleRate = s->sampleRate;
        m.volume = s->volume;
        m.cont = 1;
        sbuffin = m;
        sceSifCallRpc(gCd, 0x40, 0, &sbuffin, 0x10, sbuff_007DD840, 0x40, 0, 0);
        s->pending = 0;
    }
}

// Sets the SPU2 up: master and effect volumes to start with, every voice's switches off.
void soundInitHardware(void)
{
    sceSdRemote(1, 0x8000, 0);
    sceSdRemote(1, 0x8010, 0x980, 0x3FFF);
    sceSdRemote(1, 0x8010, 0xA80, 0x3FFF);
    sceSdRemote(1, 0x8010, 0x981, (int)(masterVolume * 16383.0f));
    sceSdRemote(1, 0x8010, 0xA81, (int)(masterVolume * 16383.0f));
    for (int i = 0; i < 2; i++) {
        sceSdRemote(1, 0x8010, i | 0xB80, 0);
        sceSdRemote(1, 0x8010, i | 0xC80, 0);
        sceSdRemote(1, 0x8010, i | 0xF80, 0);
        sceSdRemote(1, 0x8010, i | 0x1080, 0);
        if (i == 1) {
            sceSdRemote(1, 0x8010, 0xD81, 0x7FFF);
            sceSdRemote(1, 0x8010, 0xE81, 0x7FFF);
        }
        sceSdRemote(1, 0x8030, i | 0x1300, 0);
        sceSdRemote(1, 0x8030, i | 0x1400, 0);
    }
    sceSdRemote(1, 0x8010, 0x800, 0xC00);
    sceSdRemote(1, 0x8010, 0x801, 0xC0C);
}

// Sets the volume of a playing sequence, and of the channels it plays on by where it is.
void soundChangeSequenceVolume(int id, float volume)
{
    if (id == -1 || !(id & 0x8000))
        return;
    id &= 0xFF;
    sequence[id].volume = volume;
    for (int i = 0; i < 0x2B; i++) {
        if ((channelInfo[i].flags & 4) && channelInfo[i].seq == id) {
            float v = volume * channelInfo[i].volume;
            float left, right;
            pan(sequence[id].pos, sequence[id].near, sequence[id].far, &left, &right);
            left *= v;
            right *= v;
            if (left < 0.0f) left = 0.0f;
            if (right < 0.0f) right = 0.0f;
            soundChangeVolume(i, left, right);
        }
    }
}

// Plays one of the dialogs whose names start with `prefix`, in the current language, at random.
void startDlgRandom(dialogDir *dir, char *file, int stream, char *prefix, int flags)
{
    int index = -1;
    int count = 0;
    int len = strlen(prefix);
    int i;
    for (i = 0; dir[i].name[0]; i++) {
        if (!strncmp(prefix, dir[i].name, len) && dir[i].lang == language)
            count++;
    }
    if (count) {
        eRandState = eRandState * 0x19660D + 0x3C6EF35F;
        count = (int)(eRandState >> 16) % count;
        for (i = 0; dir[i].name[0]; i++) {
            if (!strncmp(prefix, dir[i].name, len) && dir[i].lang == language) {
                if (count-- <= 0) {
                    index = i;
                    break;
                }
            }
        }
        if (dir[index + 1].start != dir[index].start)
            soundStartStream(stream, file, flags, dir[index].start, dir[index + 1].start - dir[index].start,
                             dir[index].sampleRate, dir[index].volume, dir[index].loopStart);
    }
}

// One entry of an animation's event table; a frame of 0x7FFFFFFF ends the table.
struct SequenceEvent {
    int frame;                  // 0x00
    short sound;                // 0x04: index into the animation's sounds, or -1
    char pad06[0x1C - 6];
};

// The length of the animation in seconds, counting the sounds that ring on after it.
float soundComputeSequenceLength(AnimationHeader *h)
{
    float longest = 0.0f;
    if (!h->events)
        return longest;
    for (int i = 0; ((SequenceEvent *)(char *)h->events)[i].frame < 0x7FFFFFFF; i++) {
        float end = ((SequenceEvent *)(char *)h->events)[i].frame * (1.0f / 60.0f);
        if (((SequenceEvent *)(char *)h->events)[i].sound >= 0) {
            _vagHeader *vag = (_vagHeader *)(void *)h->sounds[((SequenceEvent *)(char *)h->events)[i].sound].arg;
            if (vag) {
                int samples = (vag->soundBytes >> 4) * 28;
                end += (float)samples / (float)convertEnd(vag->sampleRate);
            }
        }
        if (longest < end)
            longest = end;
    }
    return longest;
}

extern Point3 worldCameraPos;
extern Matrix34 worldCameraMatrix;

inline Point3 subtract(const Point3 &a, const Point3 &b) { return Point3(a.x - b.x, a.y - b.y, a.z - b.z); }
inline float dot(const Point3 &a, const Point3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float length(const Point3 &v) { return __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }

// Splits a sound at `at` into left and right volumes: full up to 360 units from the camera, fading out from
// `near` to `far`, panned by how far it lies along the camera's x axis.
void pan(Point3 at, float near, float far, float *left, float *right)
{
    Point3 d;
    Point3 side;
    d = subtract(at, worldCameraPos);
    float dist = length(d);
    float volume;
    if (dist > 360.0f) {
        volume = 1.0f - (dist - near) * (1.0f / (far - near));
        if (volume < 0.0f)
            volume = 0.0f;
    } else {
        volume = 1.0f;
    }
    side.x = worldCameraMatrix.m[0];
    side.y = worldCameraMatrix.m[3];
    side.z = worldCameraMatrix.m[6];
    float p = dot(d, side) * (1.0f / far);
    if (p < -1.0f)
        p = -1.0f;
    if (p > 1.0f)
        p = 1.0f;
    *left = volume * (1.0f - p);
    *right = volume * (p + 1.0f);
}

extern "C" void sceSdRemoteInit(void);
extern "C" void sceSifInitRpc(int mode);
extern "C" int sceSifBindRpc(void *client, int number, int mode);
void __assert(const char *file, unsigned int line, const char *expr, int value);
void soundInitHardware(void);
void soundRestore(bool all);
void soundUpdateAdjustments(void);
extern int IOPbuffer;

// 84/100 aligned, 0x1a4 vs 0x1ac bytes: the asserts' last argument is the $ra register (`move a3,ra`), and
// __builtin_return_address(0) reloads the saved copy instead (as in memAlloc and objectCheckObject).
// Starts the sound hardware and the IOP driver, at the given master volume (0 to 1).
// The start of the SDK's RPC client data: `serve` is set once the binding is done.
struct ClientData {
    char pad00[0x24];
    int serve;                  // 0x24
    char pad28[0x14];
};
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
void soundInit(float volume)
{
    int i;
    scePrintf("a\n");
    if (volume > 1.0f)
        masterVolume = 1.0f;
    else
        masterVolume = volume;
    if (masterVolume < 0.0f)
        masterVolume = 0.0f;
    sceSdRemoteInit();
    soundInitHardware();
    scePrintf("b\n");
    for (i = 0; i < 43; i++) {
        channelInfo[i].sound = 0;
        channelInfo[i].flags = 0;
    }
    if (batchIopBuffer)
        __assert("sound.cc", 0x517, "!batchIopBuffer", getRa());
    // PC64: addresses in the memory of the IOP
    batchIopBuffer = (int)(ptrint)sceSifAllocIopHeap(0x1000);
    scePrintf("c\n");
    if (IOPbuffer)
        __assert("sound.cc", 0x51D, "!IOPbuffer", getRa());
    IOPbuffer = (int)(ptrint)sceSifAllocIopHeap(0x1000);
    scePrintf("d\n");
    sceSifInitRpc(0);
    scePrintf("e\n");
    while (1) {
        sceSifBindRpc(gCd, 0x163A5, 0);
        i = 10000;
        while (i--)
            ;
        if ((*(ClientData *)gCd).serve != 0)
            break;
    }
    soundRestore(false);
    soundUpdateAdjustments();
}

extern int soundFrameNm;
extern int sequenceInProgress;
extern int disableSoundPlaying;
int soundPlaySound(_vagHeader *vag, Point3 *pos, float rate, float volume, float delay);
void pauseProcess(void);
void runScreaming(void);
void runSequences(void);
void runAmbient(void);
void soundFlushCommandBuffer(void);
void runMusicDucking(void);
void soundUpdateAdjustments(void);

static inline float soundMin(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a < b ? a : b;
#else
    asm("min.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}
static inline float soundMax(float a, float b)
{
    float r;
#ifdef FAYDARK_PC
    r = a > b ? a : b;
#else
    asm("max.s %0, %1, %2" : "=f"(r) : "f"(a), "f"(b));
#endif
    return r;
}

// The sound system's work for one frame. The volume goes through the inline min.s with the constant first (0x24b998, see
// tools/fakematch_exceptions.txt).
void soundFrame(void)
{
    runMusicDucking();
    for (int i = 0; i < 32; i++) {
        DelaySound *d = &delaySoundList[i];
        if (d->frame && soundFrameNm >= d->frame) {
            sequenceInProgress = d->sequence;
            soundPlaySound(d->vag, d->positioned ? &d->pos : 0, d->rate, d->volume, 0.0f);
            d->frame = 0;
        }
    }
    sequenceInProgress = -1;
    pauseProcess();
    if (!(soundFrameNm & 3))
        runScreaming();
    runSequences();
    runAmbient();
    soundFlushCommandBuffer();
    soundFrameNm++;
    if ((soundFrameNm & 7) == 1) {
        int ended[2] = { sceSdRemote(1, 0x8040, 0x1700, 0), sceSdRemote(1, 0x8040, 0x1701, 0) };
        for (int i = 0; i < 43; i++) {
            int core = channelVoiceInfo[i].core;
            int voice = channelVoiceInfo[i].voice;
            if ((ended[core] >> voice) & 1) {
                int f = channelInfo[i].flags;
                if (!(f & 0x10))
                    channelInfo[i].flags = f & ~4;
            }
        }
    }
    if (!(soundGetStreamPlayStatus(0) & 0x20)) {
        float v = soundMusicVolume + soundMusicVolume;
        soundSetStreamVolume(0, soundMin(1.0f, v) * 0.78125f);
    }
    if (disableSoundPlaying > 0)
        disableSoundPlaying--;
    if (!(soundFrameNm & 0xF))
        soundUpdateAdjustments();
}

// The SPU pitch that plays the sound at its own rate: 0x1000 is 48 kHz.
int getStockPitch(_vagHeader *vag)
{
    return (convertEnd(vag->sampleRate) << 12) / 48000;
}

// The SPU2 memory left above the last sound added.
int soundGetFreeRam()
{
    int r = 0x200000 - effectsBufferSize;
    if (nmSounds)
        r -= soundList[nmSounds - 1].end;
    return r;
}

// Raises the lock level of every sound added so far.
void soundLock(int level)
{
    for (int i = 0; i < nmSounds; i++) {
        SoundEntry *s = &soundList[i];
        if (s->lockLevel < level)
            s->lockLevel = level;
    }
}

extern "C" int strcasecmp(const char *a, const char *b);

inline _vagHeader *soundFindVag(const char *name)
{
    for (int i = 0; i < nmSounds; i++) {
        if (strcasecmp(soundList[i].name, name) == 0)
            return soundList[i].vag;
    }
    return 0;
}

// Registers a sound under a name and sends its data to SPU2 memory; a name already registered shares the data.
void soundAddSound(char *name, _vagHeader *vag, bool noUpload)
{
    vag->soundBytes = convertEnd(vag->dataSize);
    vag->pitch = getStockPitch(vag);
    _vagHeader *other = soundFindVag(name);
    if (other) {
        vag->spuAddr = other->spuAddr;
        vag->loops = other->loops;
    } else if (!noUpload) {
        int addr;
        if (nmSounds)
            addr = soundList[nmSounds - 1].end;
        else
            addr = 0x8010;
        addr = (addr + 0x3F) & ~0x3F;
        if (addr + vag->soundBytes + 0x400 < 0x200000 - effectsBufferSize) {
            vag->spuAddr = addr;
            int size = vag->soundBytes;
            unsigned char *data = vag->data;
            int loop = -1;
            for (int i = 0; i < size; i += 0x10) {
                if (data[i + 1] & 4) {
                    loop = i;
                    break;
                }
            }
            if (loop >= 0 && loop < size - 0x10)
                vag->loops = 1;
            else
                vag->loops = 0;
            transferVAG(vag, addr);
        } else {
            vag->loops = 0;
            vag->spuAddr = 0x5000;
        }
        soundList[nmSounds].end = addr + vag->soundBytes;
        soundList[nmSounds].name = name;
        soundList[nmSounds].vag = vag;
        soundList[nmSounds].lockLevel = 0;
        nmSounds++;
    }
}

void soundFadeStream(int stream);
void soundSetAudioEffect(int a, int b, int c, int d, int e);
void soundFlushCommandBuffer(void);
extern char paused;

// Silences everything: the waiting sounds, the voices, the sequences and the streams, and forgets the sounds added
// above the lock level.
void soundClear(int level)
{
    memset(delaySoundList, 0, sizeof(DelaySound) * 32);
    paused = 0;
    for (int i = 0; i < 0x2B; i++) {
        int core = channelVoiceInfo[i].core;
        channelInfo[i].sound = 0;
        channelInfo[i].flags = 0;
        koffs[core] |= 1 << channelVoiceInfo[i].voice;
        kons[core] &= ~(1 << channelVoiceInfo[i].voice);
    }
    int n;
    for (n = 0; n < nmSounds; n++) {
        if (soundList[n].lockLevel <= level)
            break;
    }
    nmSounds = n;
    for (int j = 0; j < 32; j++) {
        if (sequence[j].state.count)
            soundStopSound(j | (sequence[j].id << 8) | 0x8000);
        listDestroy(&sequence[j].owner);
    }
    StreamRequest m;
    m.addr = 0;
    m.stream = 0;
    sbuffin = m;
    sceSifCallRpc(gCd, 0x70, 0, &sbuffin, 0x10, sbuff_007DD840, 0x40, 0, 0);
    m.stream = 1;
    sbuffin = m;
    sceSifCallRpc(gCd, 0x70, 0, &sbuffin, 0x10, sbuff_007DD840, 0x40, 0, 0);
    m.stream = 2;
    sbuffin = m;
    sceSifCallRpc(gCd, 0x70, 0, &sbuffin, 0x10, sbuff_007DD840, 0x40, 0, 0);
    for (int k = 0; k < 3; k++)
        soundFadeStream(k);
    soundSetAudioEffect(0, 0, 0, 0, 0);
    soundFlushCommandBuffer();
}

struct EffectAttr {             // 0x14 bytes: the SPU2 effect settings handed to the IOP
    int core;
    int mode;                   // 0x04
    short depthL, depthR;       // 0x08
    int delay;                  // 0x0C
    int feedback;               // 0x10
};

extern int effectModeSize[];    // the SPU2 work area each effect mode needs
extern const char D_004859B0[];     // the memAlloc tag
void *memAlloc(int size, char *tag);
void memFree(void *p);

// Sets up the reverb of the second core, dropping the sounds its work area overlaps.
void soundSetAudioEffect(int mode, int depthL, int depthR, int delay, int feedback)
{
    StreamRequest m;
    sbuffin = m;
    sceSifCallRpc(gCd, 0xB0, 0, &sbuffin, 0x10, sbuff_007DD840, 0x40, 0, 0);
    effectsBufferSize = effectModeSize[mode];
    int lo = 0x1FFFFF - effectsBufferSize;
    for (int i = 0; i < nmSounds; i++) {
        _vagHeader *vag = soundList[i].vag;
        if (vag->spuAddr <= 0x1FFFFF && soundList[i].end >= lo)
            vag->spuAddr = 0x5000;
    }
    EffectAttr *attr = (EffectAttr *)memAlloc(sizeof(EffectAttr), (char *)D_004859B0);
    mode = LESSER(GREATER(mode, 0), 9);
    depthL = LESSER(GREATER(depthL, -0x8000), 0x7FFF);
    depthR = LESSER(GREATER(depthR, -0x8000), 0x7FFF);
    delay = LESSER(GREATER(delay, 0), 0x7F);
    feedback = LESSER(GREATER(feedback, 0), 0x7F);
    attr->mode = mode;
    attr->depthL = depthL;
    attr->depthR = depthR;
    attr->delay = delay;
    attr->feedback = feedback;
    sceSdRemote(1, 0x8050, 0x1D01, 0x1FFFFF);
    for (int n = 0; n < 2; n++) {
        int done = 0;
        int r = sceSdRemote(1, 0x8190, 1, n, attr->mode);
        switch (r) {
        case -210:
            done = 1;
            break;
        case -202:
            done = 1;
            break;
        case -201:
            done = 1;
            break;
        case 0:
            break;
        default:
            done = 1;
            break;
        }
        r = sceSdRemote(1, 0x80F0, n, 1);
        switch (r) {
        case -202:
            done = 1;
            break;
        case 0:
            done = 1;
            break;
        case 1:
            break;
        default:
            done = 1;
            break;
        }
        if (!done)
            break;
    }
    sceSdRemote(1, 0x81A0, 1, attr);
    sceSdRemote(1, 0x81B0, 1, attr);
    sceSdRemote(1, 0x8030, 0x1800, 0xFFFFFF);
    sceSdRemote(1, 0x8030, 0x1A00, 0xFFFFFF);
    sceSdRemote(1, 0x8030, 0x1900, 0);
    sceSdRemote(1, 0x8030, 0x1B00, 0);
    sceSdRemote(1, 0x8030, 0x1801, 0xFFFFFF);
    sceSdRemote(1, 0x8030, 0x1A01, 0xFFFFFF);
    sceSdRemote(1, 0x8030, 0x1901, 0x7FFFF);
    sceSdRemote(1, 0x8030, 0x1B01, 0x7FFFF);
    sceSdRemote(1, 0x8010, 0x800, 0xC00);
    sceSdRemote(1, 0x8010, 0x801, 0xF0F);
    sceSdRemote(1, 0x8070, 3, 1);
    memFree(attr);
    StreamRequest m2;
    sbuffin = m2;
    sceSifCallRpc(gCd, 0xC0, 0, &sbuffin, 0x10, sbuff_007DD840, 0x40, 0, 0);
}

extern "C" void *memcpy(void *dest, const void *src, __SIZE_TYPE__ n);
void soundError(char *msg);
extern const char D_004859B8[];     // "0"

// Copies a sound's ADPCM data to SPU2 memory through the IOP buffer, 4 KB at a time.
void transferVAG(_vagHeader *vag, int addr)
{
    StreamRequest m;
    sbuffin = m;
    sceSifCallRpc(gCd, 0xB0, 0, &sbuffin, 0x10, sbuff_007DD840, 0x40, 0, 0);
    char *buf = (char *)memAlloc(vag->soundBytes, (char *)D_004859B0);
    if (!buf) {
        soundError("Couldn't allocate aligned VAG body copy.");
        __assert("sound.cc", 0x70F, D_004859B8, getRa());
    }
    memcpy(buf, vag->data, vag->soundBytes);
    char *p = buf;
    FlushCache(0);
    int left = (vag->soundBytes + 0x3F) & ~0x3F;
    while (left > 0) {
        int n = LESSER(left, 0x1000);
        if (sceSdTransToIOP(p, IOPbuffer, n, 1) == -1)
            soundError("Failed to transfer to IOP.");
        p += n;
        left -= n;
        if (sceSdRemote(1, 0x80D0, 0, 0, IOPbuffer, addr, n) == -1)
            soundError("Failed to transfer to SPU2");
        addr += n;
        if (sceSdRemote(1, 0x80F0, 0, 1) == -1)
            soundError("Complete transfer to SPU2 failed");
    }
    memFree(buf);
    StreamRequest m2;
    sbuffin = m2;
    sceSifCallRpc(gCd, 0xC0, 0, &sbuffin, 0x10, sbuff_007DD840, 0x40, 0, 0);
}

extern float streamVolume[];
// Sets the volume of a stream (kept between 0 and 1) and has the sound chip told when it changed. Exact with inline min.s/max.s, the
// constant first (0x24f5d4, 0x24f5e4; see tools/fakematch_exceptions.txt), and above the definition of soundUpdateAdjustments.
void soundSetStreamVolume(int stream, float vol)
{
    vol = soundMax(0.0f, vol);
    vol = soundMin(1.0f, vol);
    if (vol != streamVolume[stream]) {
        streamVolume[stream] = vol;
        soundUpdateAdjustments();
    }
}

struct AdjBlk { int a, b, c, d; };
extern int soundStereoEnable;

// Sends the IOP driver the stereo flag and the three stream volumes (in 1/256ths, the last a full 256 once stream 2 is not playing).
void soundUpdateAdjustments(void)
{
    AdjBlk l;
    l.a = soundStereoEnable;
    l.b = (int)(streamVolume[0] * 256.0f);
    l.c = (int)(streamVolume[1] * 256.0f);
    if (!(soundGetStreamPlayStatus(2) & 0x80))
        l.d = 0x100;
    else
        l.d = (int)(streamVolume[2] * 256.0f);
    *(AdjBlk *)&sbuffin = l;
    sceSifCallRpc(gCd, 0x80, 0, &sbuffin, 0x10, sbuff_007DD840, 0x40, 0, 0);
}

struct AmbientSound {           // 0x29 bytes: one of the sounds of an ambient group
    char name[0x28];
    char played;                // 0x28
};

struct AmbientGroup {           // 0x2A8 bytes: sounds of which one plays now and then
    int minTime;                // 0x00: the wait between two of them, in seconds
    int maxTime;
    int nmSounds;               // 0x08
    int timer;                  // 0x0C: frames left before the next one
    int anim;                   // 0x10: where the volume comes from
    int animPart;               // 0x14
    AmbientSound sounds[16];    // 0x18
};

extern AmbientGroup ambientGroup[];
extern int nmAmbientGroups;
float animGetVolumeScale(int anim, int part);

// Every flag of the stream and of its parts.
inline int soundStreamFlags(int id)
{
    int flags = 0;
    if (stream[id].active)
        flags = stream[id].mask;
    for (int i = 0; i < stream[id].count; i++)
        flags |= stream[id].part[i].flags;
    return flags;
}

// Starts a sound of an ambient group on stream 2 when its wait is over. Exact with inline min.s/max.s, the constant first (0x24dd34,
// 0x24dd3c, 0x24dd40; see tools/fakematch_exceptions.txt), and with soundUpdateAdjustments defined above it (`bc1tl` at 0x24dd48).
void runAmbient(void)
{
    static char vatname[0x40];
    if (soundGetStreamPlayStatus(2) & 0x20)
        return;
    if (soundStreamFlags(2) & 0x20)
        return;
    if (soundStreamFlags(0) & 0x20)
        return;
    if (stream[2].count > 0)
        return;
    for (int i = 0; i < nmAmbientGroups; i++) {
        if (ambientGroup[i].timer-- > 0)
            continue;
        eRandState = eRandState * 0x19660D + 0x3C6EF35F;
        ambientGroup[i].timer = (int)((ambientGroup[i].minTime + (int)(eRandState >> 16) * (1.0f / 65536.0f) * (ambientGroup[i].maxTime - ambientGroup[i].minTime)) * 60.0f);
        int left = 0;
        for (int j = 0; j < ambientGroup[i].nmSounds; j++)
            if (!ambientGroup[i].sounds[j].played)
                left++;
        if (!left)
            continue;
        eRandState = eRandState * 0x19660D + 0x3C6EF35F;
        int r = (int)(eRandState >> 16) % left;
        int k;
        for (k = 0; k < ambientGroup[i].nmSounds - 1; k++)
            if (!ambientGroup[i].sounds[k].played && --r < 0)
                break;
        float vol = animGetVolumeScale(ambientGroup[i].anim, ambientGroup[i].animPart)
                    * soundMin(1.0f, soundMusicVolume + soundMusicVolume);
        vol = soundMin(1.0f, soundMax(0.0f, vol));
        if (vol != streamVolume[2]) {
            streamVolume[2] = vol;
            soundUpdateAdjustments();
        }
        DialogDirEntry *d = soundFindDialog(ambientGroup[i].sounds[k].name);
        if (d) {
            if (d[1].start != d->start) {
                sprintf(vatname, "%s.vat", engineCurrentLevelName);
                soundStartStream(2, vatname, 0x80, d->start, d[1].start - d->start, d->sampleRate, d->volume, d->loopStart);
            }
        }
        if (left < 2)
            for (int j = 0; j < ambientGroup[i].nmSounds; j++)
                ambientGroup[i].sounds[j].played = 0;
        ambientGroup[i].sounds[k].played = 1;
    }
}

extern "C" int sscanf(const char *s, const char *format, ...);
extern "C" char *strchr(const char *s, int c);
extern "C" char *strstr(const char *s, const char *find);
extern const char _ctype_[];

// The SDK's tolower, a macro there too.
#define TOLOWER(c) ({ int x = (c); ((_ctype_ + 1)[(unsigned)(x)] & 1) ? x + 0x20 : x; })

// Copies the line at the start of src and returns where it ends.
inline char *soundReadLine(char *src, char *line)
{
    while (*src && (*src == '\n' || *src == '\r'))
        src++;
    while (*src && *src != '\n' && *src != '\r')
        *line++ = *src++;
    *line = 0;
    return src;
}

// Reads the ambient groups of a level: a line with the wait ("5-10" or "7"), two lines saying
// where the volume comes from, then the names of the sounds.
void soundSetAmbientData(char *data)
{
    char line[0xA0];
    int minTime, maxTime, value;
    nmAmbientGroups = 0;
    if (!data)
        return;
    memset(ambientGroup, 0, 16 * sizeof(AmbientGroup));
    int pending = 0;
    for (int i = 0; data[i]; i++)
        data[i] = TOLOWER(data[i]);
    while (*data) {
        if (!pending)
            data = soundReadLine(data, line);
        pending = 0;
        if (line[0] == ';')
            continue;
        if (strchr(line, '-')) {
            if (sscanf(line, " %d-%d ", &minTime, &maxTime) != 2)
                continue;
        } else {
            if (sscanf(line, " %d ", &minTime) != 1)
                continue;
            maxTime = minTime;
        }
        ambientGroup[nmAmbientGroups].minTime = minTime;
        ambientGroup[nmAmbientGroups].maxTime = maxTime;
        eRandState = eRandState * 0x19660D + 0x3C6EF35F;
        ambientGroup[nmAmbientGroups].timer = (int)((ambientGroup[nmAmbientGroups].minTime
            + (int)(eRandState >> 16) * (1.0f / 65536.0f)
              * (ambientGroup[nmAmbientGroups].maxTime - ambientGroup[nmAmbientGroups].minTime)) * 60.0f);
        int sounds = 0;
        int anims = 0;
        int named = 0;
        for (;;) {
            data = soundReadLine(data, line);
            if (line[0] == ';')
                continue;
            if (!named && sscanf(line, " %d ", &value) == 1) {
                if (!anims) {
                    anims = 1;
                    ambientGroup[nmAmbientGroups].anim = value;
                } else {
                    ambientGroup[nmAmbientGroups].animPart = value;
                }
            } else if (strstr(line, ".vag")) {
                named = 1;
                sscanf(line, " %s ", ambientGroup[nmAmbientGroups].sounds[sounds].name);
                ambientGroup[nmAmbientGroups].sounds[sounds].played = 0;
                sounds++;
            } else {
                break;
            }
        }
        pending = 1;                // this line starts the next group
        ambientGroup[nmAmbientGroups].nmSounds = sounds;
        nmAmbientGroups++;
    }
}

// Starts the next part of every stream that is done with the one before.
bool runStreamQueing(void)
{
    sceSifCallRpc(gCd, 0x50, 0, &sbuffin, 0, sbuff_007DD840, 0x40, 0, 0);
    StreamPlayed played[3];
    for (int i = 0; i < 3; i++) {
        played[i].a = sbuff_007DD840[i].a;
        played[i].b = sbuff_007DD840[i].b;
        played[i].c = sbuff_007DD840[i].c;
        played[i].played = sbuff_007DD840[i].played;
    }
    bool started = false;
    for (int i = 0; i < 3; i++) {
        if (!stream[i].count)
            continue;
        if ((stream[i].part[0].flags & 4) && stream[i].active)
            continue;
        if (stream[i].part[0].flags & 8)
            continue;
        if (stream[i].part[0].flags & 2) {
            if (played[i].c) {
                StreamRequest m;
                m.stream = i;
                m.addr = 0;
                sbuffin = m;
                sceSifCallRpc(gCd, 0x70, 0, &sbuffin, 0x10, sbuff_007DD840, 0x40, 0, 0);
                continue;
            }
            StreamRequest m;
            m.stream = i;
            sbuffin = m;
            sceSifCallRpc(gCd, 0x60, 0, &sbuffin, 0x10, sbuff_007DD840, 0x40, 0, 0);
        }
        StreamPart next = stream[i].part[0];
        for (int j = 0; j < stream[i].count - 1; j++)
            stream[i].part[j] = stream[i].part[j + 1];
        stream[i].count--;
        strcpy((char *)&stream[i], next.name);
        stream[i].mask = next.flags;
        stream[i].filePos = next.filePos;
        stream[i].start = next.start;
        stream[i].bytes = next.size;
        stream[i].active = next.left;
        stream[i].sampleRate = next.sampleRate;
        stream[i].loopStart = next.loopStart;
        stream[i].volume = next.volume;
        stream[i].f28 = played[i].a;
        StreamRequest m;
        m.stream = i;
        m.addr = 0x3FFF;
        sbuffin = m;
        sceSifCallRpc(gCd, 0x70, 0, &sbuffin, 0x10, sbuff_007DD840, 0x40, 0, 0);
        if (stream[i].pending) {
            StreamRequest r;
            r.stream = i;
            r.addr = stream[i].pending;
            r.sampleRate = stream[i].sampleRate;
            r.volume = stream[i].volume;
            r.cont = 1;
            sbuffin = r;
            sceSifCallRpc(gCd, 0x40, 0, &sbuffin, 0x10, sbuff_007DD840, 0x40, 0, 0);
            stream[i].pending = 0;
        }
        started = true;
    }
    return started;
}

int cdIsBusy(void);
int cdCheckForFileInCurrentLayer(char *name);
void cdLoadAsyncIOP(char *name, int addr, char *done, int size, int offset);
bool runStreamQueing(void);

// Keeps the IOP rings of the streams filled, one disc read at a time.
void runScreaming(void)
{
    static char loadDone = 1;
    static char loadInProgress;
    static int loadVoice;
    static int loadAmount;
    static int loadSampleRate;
    static int loadStereo;
    static int preloadAmount;

    if (cdIsBusy() || !loadDone)
        return;
    if (loadInProgress) {
        loadInProgress = 0;
        int first = stream[loadVoice].start == stream[loadVoice].filePos;
        stream[loadVoice].filePos += loadAmount;
        stream[loadVoice].active -= loadAmount;
        if (preloadAmount > 0
            && (stream[loadVoice].used || (stream[loadVoice].count && stream[loadVoice].part[0].name[0]))) {
            stream[loadVoice].pending += preloadAmount;
            preloadAmount = 0;
        }
        int v = loadVoice;
        int amount = loadAmount;
        if (stream[v].used) {
            StreamRequest m;
            m.stream = v;
            m.addr = amount;
            m.sampleRate = loadSampleRate;
            m.volume = loadStereo;
            m.cont = first;
            if (amount > 0) {
                sbuffin = m;
                sceSifCallRpc(gCd, 0x40, 0, &sbuffin, 0x10, sbuff_007DD840, 0x40, 0, 0);
            }
            if (!stream[loadVoice].active && (stream[loadVoice].mask & 1)) {
                int loop = (stream[loadVoice].loopStart * 2) & ~0x7FF;
                stream[loadVoice].filePos = stream[loadVoice].start + loop;
                stream[loadVoice].active = stream[loadVoice].bytes - loop;
            }
        }
    }
    sceSifCallRpc(gCd, 0x50, 0, &sbuffin, 0, sbuff_007DD840, 0x40, 0, 0);
    StreamPlayed played[3];
    for (int i = 0; i < 3; i++) {
        played[i].a = sbuff_007DD840[i].a;
        played[i].b = sbuff_007DD840[i].b;
        played[i].c = sbuff_007DD840[i].c;
        played[i].played = sbuff_007DD840[i].played;
    }
    if (runStreamQueing())
        return;
    for (int i = 0; i < 3; i++) {
        if (!stream[i].iopBuffer)
            continue;
        StreamSlot *s = &stream[i];
        int size = stream[i].iopSize;
        int write = (played[i].a + stream[i].pending) % size;
        int room = size - (write - played[i].b + size) % size;
        room -= 0x800;
        if (room < size >> 1)
            continue;
        room = LESSER(room, size - write);
        room &= ~0x7FF;
        if (room <= 0)
            continue;
        if (s->used && s->active > 0 && cdCheckForFileInCurrentLayer((char *)s)) {
            room = LESSER(room, s->active);
            cdLoadAsyncIOP((char *)s, s->iopBuffer + write, &loadDone, (room + 0x7FF) & ~0x7FF,
                           s->filePos);
            loadInProgress = 1;
            loadVoice = i;
            loadAmount = room;
            loadSampleRate = s->sampleRate;
            loadStereo = s->volume;
            preloadAmount = 0;
            return;
        }
        if (!(s->mask & 1) && s->count > 0 && s->part[0].name[0]
            && s->part[0].left > 0 && cdCheckForFileInCurrentLayer(s->part[0].name)) {
            room = LESSER(room, s->part[0].left);
            cdLoadAsyncIOP(s->part[0].name, s->iopBuffer + write, &loadDone, (room + 0x7FF) & ~0x7FF,
                           s->part[0].filePos);
            s->part[0].filePos += room;
            s->part[0].left -= room;
            loadInProgress = 1;
            loadVoice = i;
            loadSampleRate = s->sampleRate;
            loadStereo = s->volume;
            preloadAmount = room;
            loadAmount = 0;
            return;
        }
    }
}

int gameIsPaused(void);

// Stills the voices while the game is paused and gives them their pitch back after.
void pauseProcess(void)
{
    if (gameIsPaused() && !paused) {
        for (int i = 0; i < 0x2B; i++) {
            int f = channelInfo[i].flags;
            if ((f & 5) && !(f & 8)) {
                soundSetParam(channelVoiceInfo[i].core | (channelVoiceInfo[i].voice << 1) | 0x200, 0);
                channelInfo[i].flags = f | 2;
            }
        }
        paused = 1;
    }
    if (!gameIsPaused() && paused) {
        for (int i = 0; i < 0x2B; i++) {
            int f = channelInfo[i].flags;
            if (f & 2) {
                soundSetParam(channelVoiceInfo[i].core | (channelVoiceInfo[i].voice << 1) | 0x200,
                              channelInfo[i].pitch);
                channelInfo[i].flags = f & ~2;
            }
        }
        paused = 0;
    }
}

extern "C" int sceSifQueryMaxFreeMemSize(void);

// Tells the IOP driver which ring a stream has.
struct StreamRing {
    int stream;
    int addr;
    int size;
};

// The largest block of IOP memory that is free.
static inline int queryMaxSize()
{
    int maxSize = sceSifQueryMaxFreeMemSize();
    scePrintf("maxSize=%dk\n", maxSize >> 10);
    return maxSize;
}

// Gives the streams their rings in IOP memory, in as few allocations as fit, and tells the IOP driver about them.
void soundRestore(bool all)
{
    int done = 0;
    int allocations = 0;
    int maxSize;
    if (all) {
        streamBufferSize[0] = 0x32000;
        soundInitHardware();
    }
    while ((maxSize = queryMaxSize()) >= 0x4000) {
        int total = streamBufferSize[done] + 0x1000;
        int count = 1;
        for (int i = done + 1; i < 3; i++) {
            int next = total + streamBufferSize[i] + 0x1000;
            if (next <= maxSize) {
                total = next;
                count++;
            } else {
                break;
            }
        }
        int bytes = total < maxSize ? total : maxSize;
        scePrintf("tot=%d maxSize=%d\n", total, maxSize);
        int buffer = (int)(ptrint)sceSifAllocIopHeap(bytes);        // PC64: an address in the memory of the IOP
        if (!buffer)
            __assert("sound.cc", 0x4CE, "buffer", getRa());
        if (streamAllocation[allocations])
            __assert("sound.cc", 0x4CF, "!streamAllocation[nmAllocations]", getRa());
        streamAllocation[allocations] = buffer;
        allocations++;
        if (count == 1) {
            stream[done].iopBuffer = buffer + 0x800;
            stream[done].iopSize = bytes - 0x1000;
            done++;
        } else {
            for (int i = 0; i < count; i++) {
                int size = streamBufferSize[i];      // retail's mistake: i counts from 0 here, not from done
                stream[done].iopBuffer = buffer + 0x800;
                stream[done].iopSize = size;
                buffer += size + 0x1000;
                done++;
            }
        }
        if (done >= 4)
            __assert("sound.cc", 0x4E0, "nmStreamsAllocated<=NMSTREAMS", getRa());
        if (done >= 3)
            break;
    }
    for (int i = done; i < 3; i++) {
        stream[i].iopBuffer = 0;
        stream[i].iopSize = 0;
    }
    scePrintf("made %d allocations\n", allocations);
    for (int i = 0; i < 3; i++) {
        scePrintf("%d: %d %d\n", i, stream[i].iopBuffer, stream[i].iopSize);
        stream[i].filePos = 0;
        StreamRing m;
        m.stream = i;
        m.addr = stream[i].iopBuffer;
        m.size = stream[i].iopSize;
        char *packet = (char *)&sbuffin;
        memcpy(packet, &m, sizeof(m));
        stream[i].used = 0;
        sceSifCallRpc(gCd, 0x30, 0, &sbuffin, 0xC, sbuff_007DD840, 0x40, 0, 0);
    }
    sceSifCallRpc(gCd, 0x20, 0, &sbuffin, 0, sbuff_007DD840, 0x40, 0, 0);
}

extern float sequenceVolume;
int findChannel(void);

// Starts a sound on a free voice, or queues it when it has a delay (in seconds). Returns the channel, or -1.
int soundPlaySound(_vagHeader *vag, Point3 *pos, float rate, float volume, float delay)
{
    if (disableSoundPlaying)
        return -1;
    if (delay > 0.0f) {
        for (int i = 0; i < 32; i++) {
            DelaySound *d = &delaySoundList[i];
            if (!d->frame) {
                d->vag = vag;
                if (pos) {
                    d->pos = *pos;
                    d->positioned = 1;
                } else {
                    d->positioned = 0;
                }
                d->rate = rate;
                d->volume = volume * sequenceVolume;
                d->frame = soundFrameNm + (int)(delay * 60.0f);
                d->sequence = sequenceInProgress;
                break;
            }
        }
        return -1;
    }
    if (vag->loops && sequenceInProgress != -1) {
        for (int i = 0; i < 0x2B; i++) {
            if (channelInfo[i].seq == sequenceInProgress && channelInfo[i].sound == (ChannelSound *)vag)
                return -1;
        }
    }
    if (vag->loops && sequenceInProgress == -1)
        return -1;
    int channel = findChannel();
    if (channel == -1)
        return -1;
    int pitch = LESSER(GREATER((int)(vag->pitch * rate), 0), 0x3FFF);
    channelInfo[channel].flags = 4;
    int core = channelVoiceInfo[channel].core;
    int voice = channelVoiceInfo[channel].voice;
    channelInfo[channel].sound = (ChannelSound *)vag;
    if (vag->loops)
        channelInfo[channel].flags = 0x14;
    channelInfo[channel].pitch = pitch;
    channelInfo[channel].seq = sequenceInProgress;
    if (sequenceInProgress != -1)
        channelInfo[channel].spin = sequence[sequenceInProgress].id;
    channelInfo[channel].volume = volume;
    volume *= sequenceVolume;
    if (sequenceInProgress != -1 && sequence[sequenceInProgress].paused)
        channelInfo[channel].flags |= 8;
    float left, right;
    if (pos) {
        if (sequenceInProgress != -1)
            pan(*pos, sequence[sequenceInProgress].near, sequence[sequenceInProgress].far, &left, &right);
        else
            pan(*pos, 360.0f, 840.0f, &left, &right);
    } else {
        left = 1.0f;
        right = 1.0f;
    }
    left *= volume;
    right *= volume;
    if (left <= 0.0f && right <= 0.0f && !vag->loops)
        return -1;
    soundChangeVolume(channel, left, right);
    int id = core | (voice << 1);
    soundSetParam(id | 0x200, pitch);
    soundSetAddr(id | 0x2040, vag->spuAddr);
    soundSetParam(id | 0x300, 0xFF);
    soundSetParam(id | 0x400, 0x1FC0);
    soundSetAddr(id | 0x2140, 0x5000);
    kons[core] |= 1 << voice;
    koffs[core] &= ~(1 << voice);
    return channel;
}
