// Small members of srs/VISoundDevice*.
#define VILIST_INLINE
#include "visounddevice.h"

extern "C" char *strcpy(char *, const char *);
void SetIopFunction(unsigned int function, int arg);
extern int sIopFunctionData[];

int VISoundDevice::Process()
{
    return 0;
}

void VISoundDevice::SetBgmVolume(int a0, float a1)
{
    bgmVolume = a1;
}

void VISoundDevice::EnableBgmFading(int a0)
{
}

int VISoundDevice::CreateDevice()
{
    return 0;
}

int VISoundDevice::ReleaseDevice()
{
    return 0;
}

void VISoundDevice::SetBgmVersion(int version)
{
    sBgmVersion = version;
}

int VISoundDevice::BgmVersion()
{
    return sBgmVersion;
}

int VISoundDevice::Close()
{
    Reset();
    return 0;
}

VISound *VISoundDevice::Sound(int i)
{
    if (i == -1)
        return 0;
    return sounds[i];
}

int VISoundDevice::ShareSound(int i)
{
    VISound *s = sounds[i];
    if (!s)
        return -1;
    s->AddUser();
    return 0;
}

int VISoundDevice::PlayBgm(int stream, const char *name)
{
    strcpy(bgmNames[stream], name);
    return 0;
}

void VISoundDevice::StopAllBgm()
{
    bgmNames[0][0] = 0;
    bgmNames[1][0] = 0;
    if (bgmPlaying[0]) {
        sIopFunctionData[0] = 0;
        SetIopFunction(14, 1);
        bgmPlaying[0] = 0;
    }
}

int VISoundDevice::IsBgmPlaying(int stream)
{
    return bgmPlaying[0] != 0;
}

int VISoundDevice::BgmBufferSize()
{
    int size = 0x4000;
    if (sBgmVersion) {
        if (sBgmVersion == 1)
            size = 0x10000;
    }
    return size * 2;
}

int VISoundDevice::IsPlaying(int handle)
{
    return Playback(handle) != 0;
}

int VISoundDevice::Pitch(int handle)
{
    VIPlayback *p = Playback(handle);
    if (!p)
        return 0x1000;
    return p->pitch;
}

float VISoundDevice::Volume(int handle)
{
    VIPlayback *p = Playback(handle);
    return p ? p->volume : 0.0f;
}

float VISoundDevice::Pan(int handle)
{
    VIPlayback *p = Playback(handle);
    return p ? p->pan : 0.0f;
}

void VISoundDevice::DeallocateChannels(unsigned long mask)
{
    usedChannels &= ~mask;
}

int VISoundDevice::ChannelCount(unsigned long mask)
{
    int count = 0;
    for (int i = 0; i < 46; i++)
        count += (mask >> i) & 1;
    return count;
}

int VISoundDevice::FirstChannel(unsigned long mask)
{
    for (int i = 0; i < 46; i++)
        if ((mask >> i) & 1)
            return i;
    return -1;
}

int VISoundDevice::NextChannel(unsigned long mask, int channel)
{
    for (int i = channel + 1; i < 46; i++)
        if ((mask >> i) & 1)
            return i;
    return -1;
}

VIPlayback *VISoundDevice::Playback(int handle)
{
    VIPlayback *p = playing[(handle & 0xFF) % 46];
    if (p && p->handle == handle)
        return p;
    return 0;
}

VIPlayback *VISoundDevice::FirstPlayback()
{
    VILNode *n = active.head;
    return n->next ? (VIPlayback *)n : 0;
}

VIPlayback *VISoundDevice::NextPlayback(VIPlayback *p)
{
    VILNode *n = p->next;
    return n->next ? (VIPlayback *)n : 0;
}

void VISoundDevice::CloseSpuMem()
{
    if (spuBlocks)
        delete[] spuBlocks;
    spuFree.Init();
    spuUnused.Init();
}

void VISoundDevice::CloseXmMem()
{
    if (xmBlocks)
        delete[] xmBlocks;
    xmBlocks = 0;
    xmFree.Init();
    xmUnused.Init();
}

// Hands *from over to the device, which transfers it to sound memory.
int VISoundDevice::BeginAdpcmTransfer(void **from, unsigned int address, int size, int *status)
{
    void *buffer = *from;
    remaining = size;
    spuAddress = address;
    xmAddress = -1;
    done = status;
    source = (char *)buffer;
    idle = 0;
    data = buffer;
    *from = 0;
    return 0;
}

int VISoundDevice::BeginXmTransfer(void **from, unsigned int xm, unsigned int samples, int size, int *status)
{
    void *buffer = *from;
    data = 0;
    xmAddress = xm;
    idle = 0;
    source = (char *)buffer;
    spuAddress = -1;
    xmStart = xm;
    xmSamples = samples;
    done = status;
    remaining = size;
    return 0;
}
