// srs/VISoundDevice: its sounds, the memory of the sound processors, and the calls that go there.
#include "visounddevice.h"

extern "C" {
int printf(const char *format, ...);
int sceSifCheckStatRpc(void *client);
int sceSifCallRpc(void *client, int number, int mode, void *send, int sendSize, void *receive, int receiveSize, void (*end)(void *), void *endParam);
}
#ifndef FAYDARK_PC
void *operator new(__SIZE_TYPE__ size) throw();
void *operator new[](__SIZE_TYPE__ size) throw();
#endif

extern int sSend[128] __asm__("sSend_011EDB00");        // the number of calls; for each its number, the size of its data, and the data
extern int sRecv[] __asm__("sRecv_011EDD00");
extern char sSifClient[] __asm__("sSifClient_011EE108");
extern int sIopFunctionData[];
extern int sFunctionIndex;
void SetIopFunction(unsigned int function, int size);

inline int RoundUp64(int size)
{
    return (size + 63) / 64 * 64;
}

int VISoundDevice::Init()
{
    active.Init();
    free.Init();
    int i;
    for (i = 0; i < 128; i++)
        sounds[i] = 0;
    for (i = 0; i < 46; i++)
        playing[i] = 0;
    for (i = 0; i < 46; i++)
        free.AddTail(&playbacks[i]);
    usedChannels = 0;
    time = 0;
    nextHandle = 0x16062;
    remaining = 0;
    dma = 0;
    chunk = 0;
    idle = 1;
    bgmBuffer = 0;
    bgmNames[0][0] = 0;
    bgmNames[1][0] = 0;
    bgmPlaying[0] = 0;
    bgmWanted[0] = 0;
    bgmVolume = 1.0f;
    bgmFade = 0;
    bgmLevel = 0;
    outputMode = 1;
    for (i = 0; i < 2; i++)
        classVolume[i] = 1.0f;
    data = 0;
    return 0;
}

int VISoundDevice::CreateSound(VISound::TYPE type, int hold)
{
    VISound *sound;
    switch (type) {
    case VISound::WAVE:
        sound = new VIWave;
        break;
    case VISound::XM:
        sound = new VIXm;
        break;
    default:
        return -1;
    }
    if (!sound)
        return -1;
    int i;
    for (i = 0; i < 128; i++) {
        if (!sounds[i]) {
            sounds[i] = sound;
            break;
        }
    }
    if (i == 128) {
        delete sound;
        return -1;
    }
    if (hold)
        sound->users++;
    return i;
}

void VISoundDevice::Stop(int id)
{
    VIPlayback *playback = Playback(id);
    if (playback) {
        VISound *sound = 0;
        if (playback->sound != -1)
            sound = sounds[playback->sound];
        if (sound && sound->Type() != VISound::WAVE) {
            if (sound->Type() == VISound::XM) {
                sIopFunctionData[0] = playback->channels & 0xFFFFFF;
                sIopFunctionData[1] = playback->channels >> 24;
                SetIopFunction(9, 2);
            }
        }
        StopChannels(playback->channels);
        DeallocateChannels(playback->channels);
        playing[(playback->handle & 0xFF) % 46] = 0;
        DeletePlayback(playback);
    }
}

int VISoundDevice::InitSpuMem()
{
    spuBlocks = new VIMemoryBlock[128];
    for (int i = 0; i < 128; i++)
        spuUnused.AddTail(&spuBlocks[i]);
    VIMemoryBlock *block = (VIMemoryBlock *)spuUnused.RemHead();
    block->address = 0x5040;
    block->size = 0x1F9FC0;
    spuFree.AddTail(block);
    return 0;
}

// 0 if there is no piece that is large enough.
unsigned int VISoundDevice::AllocXmMem(int size)
{
    int wanted = RoundUp64(size);
    if (sBgmVersion == 1 && wanted < 0xC000)
        wanted = 0xC000;
    printf("Allocating %d bytes for XM\n", size);
    for (VIMemoryBlock *block = (VIMemoryBlock *)xmFree.head; block->next; block = (VIMemoryBlock *)block->next) {
        if (block->size >= wanted) {
            unsigned int address = block->address;
            block->size -= wanted;
            block->address += wanted;
            if (block->size == 0) {
                block->Remove();
                xmUnused.AddTail(block);
            }
            int total = 0;
            for (VIMemoryBlock *left = (VIMemoryBlock *)xmFree.head; left->next; left = (VIMemoryBlock *)left->next)
                total += left->size;
            printf("Total remaining: %d\n", total);
            return address;
        }
    }
    printf("AllocXmMem() FAILED\n");
    return 0;
}

int VISoundDevice::DebugResources()
{
    int total = 0;
    int waves = 0;
    int xms = 0;
    for (int i = 0; i < 128; i++) {
        if (sounds[i]) {
            int type = sounds[i]->Type();
            if (type == VISound::WAVE) {
                VIWave *wave = (VIWave *)sounds[i];
                waves++;
                if (wave->buffer)
                    total += wave->size + sizeof(VIWave);
                else
                    total += sizeof(VIWave);
            } else {
                VIXm *xm = (VIXm *)sounds[i];
                xms++;
                total += (xm->data ? xm->size + sizeof(VIXm) : sizeof(VIXm)) + (xm->samples ? xm->samplesSize : 0);
            }
        }
    }
    printf("Sound Device Memory Usage\n");
    printf("---------------------------------------------\n");
    printf("Waves             : %d\n", waves);
    printf("XMs               : %d\n", xms);
    printf("Total Mem         : %d Bytes\n", total);
    printf("Sound Device Ovhd : %d Bytes\n", 6016);
    printf("---------------------------------------------\n");
    return 0;
}

unsigned int VISoundDevice::AllocSpuMem(int size)
{
    int wanted = RoundUp64(size);
    for (VIMemoryBlock *block = (VIMemoryBlock *)spuFree.head; block->next; block = (VIMemoryBlock *)block->next) {
        if (block->size >= wanted) {
            unsigned int address = block->address;
            block->size -= wanted;
            block->address += wanted;
            if (block->size == 0) {
                block->Remove();
                spuUnused.AddTail(block);
            }
            return address;
        }
    }
    printf("AllocSpuMem( %d ) request failed.\n", size);
    return 0;
}

// The free pieces are in the order of their addresses.
void VISoundDevice::FreeSpuMem(unsigned int address, int size)
{
    int rounded = RoundUp64(size);
    VIMemoryBlock *block = (VIMemoryBlock *)spuUnused.RemHead();
    block->address = address;
    block->size = rounded;
    int placed = 0;
    for (VIMemoryBlock *other = (VIMemoryBlock *)spuFree.head; other->next; other = (VIMemoryBlock *)other->next) {
        if (block->address < other->address) {
            block->InsertAfter(other->prev);
            placed = 1;
            break;
        }
    }
    if (!placed)
        spuFree.AddTail(block);
    MergeFreeSpuMem();
}

void VISoundDevice::MergeFreeSpuMem()
{
    VIMemoryBlock *block = (VIMemoryBlock *)spuFree.head;
    while (block->next) {
        VIMemoryBlock *next = (VIMemoryBlock *)block->next;
        if (next->next && block->address + block->size == next->address) {
            next->address = block->address;
            next->size += block->size;
            block->Remove();
            spuUnused.AddTail(block);
        }
        block = next;
    }
}

int VISoundDevice::InitXmMem(unsigned int address, int size)
{
    address = (address + 63) / 64 * 64;
    size = (size - 128 + 63) / 64 * 64;
    xmBlocks = new VIMemoryBlock[128];
    for (int i = 0; i < 128; i++)
        xmUnused.AddTail(&xmBlocks[i]);
    VIMemoryBlock *block = (VIMemoryBlock *)xmUnused.RemHead();
    block->address = address;
    block->size = size;
    xmFree.AddTail(block);
    return 0;
}

void VISoundDevice::FreeXmMem(unsigned int address, int size)
{
    int rounded = RoundUp64(size);
    if (sBgmVersion == 1 && rounded < 0xC000)
        rounded = 0xC000;
    VIMemoryBlock *block = (VIMemoryBlock *)xmUnused.RemHead();
    block->address = address;
    block->size = rounded;
    int placed = 0;
    for (VIMemoryBlock *other = (VIMemoryBlock *)xmFree.head; other->next; other = (VIMemoryBlock *)other->next) {
        if (block->address < other->address) {
            block->InsertAfter(other->prev);
            placed = 1;
            break;
        }
    }
    if (!placed)
        xmFree.AddTail(block);
    MergeFreeXmMem();
}

void VISoundDevice::MergeFreeXmMem()
{
    VIMemoryBlock *block = (VIMemoryBlock *)xmFree.head;
    while (block->next) {
        VIMemoryBlock *next = (VIMemoryBlock *)block->next;
        if (next->next && block->address + block->size == next->address) {
            next->address = block->address;
            next->size += block->size;
            block->Remove();
            xmUnused.AddTail(block);
        }
        block = next;
    }
}

int FlushIopCommand(bool async)
{
    if (sceSifCheckStatRpc(sSifClient))
        return -1;
    if (sSend[0] == 0)
        return -2;
    sceSifCallRpc(sSifClient, 0x80F0, async != 0, sSend, 512, sRecv, 512, 0, 0);
    int size = sFunctionIndex;
    sSend[0] = 0;
    sFunctionIndex = 0;
    return size;
}

void SetIopFunction(unsigned int function, int size)
{
    if (sFunctionIndex + size + 3 < 128) {
        sSend[sFunctionIndex + 1] = function;
        sSend[sFunctionIndex + 2] = size;
        for (int i = 0; i < size; i++)
            sSend[sFunctionIndex + 3 + i] = sIopFunctionData[i];
        sFunctionIndex += 2;
        sFunctionIndex += size;
        sSend[0]++;
    }
}
