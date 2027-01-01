// VISoundDevice, the sounds and what plays: srs/VISoundDevice, VISound, VIWave, VIXm.
#ifndef VISOUNDDEVICE_H
#define VISOUNDDEVICE_H

#include "vilist.h"
#include "vidictionary.h"

class VISoundDevice;
class VIWave;
class VIXm;

enum VISOUNDCLASS { VISOUNDCLASS_EFFECT, VISOUNDCLASS_MUSIC };

class VISound : public VIResource {
public:
    enum TYPE { WAVE, XM };

#ifdef VISOUND_CTOR             // vixm_ctor.cpp and viwave_ctor.cpp, which expand it
    VISound(int newType) { type = newType; }
#endif
    virtual ~VISound() = 0;
    virtual float Volume() const = 0;
    virtual void SetVolume(float newVolume) = 0;
    virtual float Pan() const = 0;
    virtual void SetPan(float newPan) = 0;
    virtual int IsCached() = 0;
    int Type() const;
    VIWave *AsWave();
    VIXm *AsXm();

    int type;                   // 0x08: a TYPE
    // The table of the virtual functions is at 0x0C.
};

// A sound in the format of the sound processor (ADPCM), one or two channels.
class VIWave : public VISound {
public:
    VIWave();
    virtual ~VIWave();          // the table is at 0x0C
    virtual float Volume() const;
    virtual void SetVolume(float newVolume);
    virtual float Pan() const;
    virtual void SetPan(float newPan);
    virtual int IsCached();

    int Create(VISoundDevice &newDevice, int newChannels, int unused, int newFrames, int newLoopStart);
    int Destroy();
    int Allocate(VISoundDevice &newDevice);
    int Deallocate();
    int Format() const;
    int ChannelCount() const;
    int SampleSize() const;
    int SampleFrameCount() const;
    int SampleRate() const;
    void SetSampleRate(int newRate);
    int LockBuffer(unsigned char **out);
    int UnlockBuffer();
    int Loops() const { return loopStart != 0; }        // ours

    int format;                 // 0x10
    int channels;               // 0x14: 1 or 2
    int sampleSize;             // 0x18
    int samples;                // 0x1C: of each channel
    int rate;                   // 0x20
    int loopStart;              // 0x24: 0 if it does not repeat
    int cached;                 // 0x28
    float volume;               // 0x2C
    float pan;                  // 0x30
    void *buffer;               // 0x34
    int size;                   // 0x38
    unsigned int spuAddress;    // 0x3C
    int unknown40;
    int unknown44;              // 0x44: set to 0 by Allocate, as 0x4C and 0x50
    int unknown48;
    int unknown4C;
    int unknown50;
    int unknown54;              // 0x54: set to 1 by Allocate
    VISoundDevice *device;      // 0x58
};

// How the data of a VIXm begins.
struct VIXmModule {
    char unknown0[8];
    short channels;             // 0x08
};

// A piece of music: the notes and the samples.
class VIXm : public VISound {
public:
    VIXm();
    virtual ~VIXm();
    virtual float Volume() const;
    virtual void SetVolume(float newVolume);
    virtual float Pan() const;
    virtual void SetPan(float newPan);
    virtual int IsCached();
    int Create(VISoundDevice &newDevice, void *header, int headerSize, void *newSamples, int newSamplesSize);
    void Destroy();
    void SetRepeat(int on);
    int ChannelCount() const;

    VISoundDevice *device;      // 0x10
    unsigned int spuAddress;    // 0x14: of the samples
    unsigned int xmAddress;     // 0x18: of the notes, in the memory of the IOP
    int xmCached;               // 0x1C
    int samplesCached;          // 0x20
    void *data;                 // 0x24: a VIXmModule and what follows it
    int size;                   // 0x28
    void *samples;              // 0x2C
    int samplesSize;            // 0x30
    int repeat;                 // 0x34
    float volume;               // 0x38
    float pan;                  // 0x3C
};

class VIPlayback : public VILNode {
public:
    unsigned long channels;     // 0x10
    int priority;               // 0x18
    int sound;                  // 0x1C: -1 for none
    int handle;                 // 0x20
    int pitch;                  // 0x24: 4096 is that of the sound
    float volume;               // 0x28
    float pan;                  // 0x2C
    int started;                // 0x30
    VISOUNDCLASS soundClass;    // 0x34
};

struct VIMemoryBlock : public VILNode {
    unsigned int address;       // 0x10
    int size;                   // 0x14
};

class VISoundDevice {
public:
    VISoundDevice();
    int Init();
    int Reset();
    int Process();
    int CreateSound(VISound::TYPE type, int hold);
    int StreamBgm();
    int Play(int sound, int priority, VISOUNDCLASS soundClass);
    void Stop(int id);
    void SetPitch(int handle, int pitch);
    void SetVolume(int handle, float volume);
    void SetPan(int handle, float pan);
    int Flush();
    unsigned long AllocateChannels(int count, int priority);
    int InitSpuMem();
    unsigned int AllocXmMem(int size);
    int IdleTransfer();
    int DebugResources();
    ~VISoundDevice();
    static void SetBgmVersion(int version);
    static int BgmVersion();
    int Close();
    VISound *Sound(int index);
    int ShareSound(int i);
    int ReleaseSound(int sound, VIDictionary &dictionary);
    int PlayBgm(int stream, const char *name);
    void StopBgm(int track);
    void StopAllBgm();
    int IsBgmPlaying(int stream);
    void SetBgmVolume(int track, float volume);
    void EnableBgmFading(int on);
    int BgmBufferSize();
    int IsPlaying(int handle);
    int Pitch(int handle);
    float Volume(int handle);
    float Pan(int handle);
    void SetSoundClassVolume(VISOUNDCLASS soundClass, float volume);
    void SetOutputMode(int mode);
    int CreateDevice();
    int ReleaseDevice();
    void DeallocateChannels(unsigned long mask);
    int ChannelCount(unsigned long mask);
    void StopChannels(unsigned long channels);
    int FirstChannel(unsigned long mask);
    int NextChannel(unsigned long mask, int channel);
    VIPlayback *NewPlayback();
    void DeletePlayback(VIPlayback *playback);
    VIPlayback *Playback(int handle);
    VIPlayback *FirstPlayback();
    VIPlayback *NextPlayback(VIPlayback *playback);
    void CloseSpuMem();
    unsigned int AllocSpuMem(int size);
    void FreeSpuMem(unsigned int address, int size);
    void MergeFreeSpuMem();
    int InitXmMem(unsigned int address, int size);
    void CloseXmMem();
    void FreeXmMem(unsigned int address, int size);
    void MergeFreeXmMem();
    int BeginAdpcmTransfer(void **from, unsigned int address, int size, int *whenDone);
    int BeginXmTransfer(void **from, unsigned int xm, unsigned int samples, int size, int *whenDone);
    float ClassVolume(VISOUNDCLASS soundClass, float volume) const { return classVolume[soundClass] * volume; }

    static int sBgmVersion;

    unsigned long usedChannels; // 0x0000
    VIPlayback playbacks[46];   // 0x0008
    VISound *sounds[128];       // 0x0A18
    int time;                   // 0x0C18
    VIPlayback *playing[46];    // 0x0C1C: by the handle
    VILList active;             // 0x0CD4: VIPlayback
    VILList free;               // 0x0CE0: VIPlayback
    int nextHandle;             // 0x0CEC
    VILList spuFree;            // 0x0CF0: VIMemoryBlock
    VILList spuUnused;          // 0x0CFC: VIMemoryBlock
    VIMemoryBlock *spuBlocks;   // 0x0D08
    VILList xmFree;             // 0x0D0C: VIMemoryBlock
    VILList xmUnused;           // 0x0D18: VIMemoryBlock
    VIMemoryBlock *xmBlocks;    // 0x0D24
    void *iopBuffer;            // 0x0D28
    int unknownD2C[2];
    char *source;               // 0x0D34: what is on its way
    int remaining;              // 0x0D38
    int spuAddress;             // 0x0D3C: -1 for none
    ptrint xmAddress;           // 0x0D40: -1 for none
    int xmStart;                // 0x0D44
    int xmSamples;              // 0x0D48
    int chunk;                  // 0x0D4C
    unsigned int dma;           // 0x0D50
    int idle;                   // 0x0D54
    int *done;                  // 0x0D58
    void *data;                 // 0x0D5C
    float classVolume[2];       // 0x0D60: by VISOUNDCLASS
    int outputMode;             // 0x0D68
    char bgmNames[2][256];      // 0x0D6C
    char bgmPlaying[256];       // 0x0F6C
    char bgmWanted[256];        // 0x106C
    int bgmFade;                // 0x116C: -1 out, 1 in
    float bgmLevel;             // 0x1170
    float bgmVolume;            // 0x1174
    int bgmBuffer;              // 0x1178
};

#endif
