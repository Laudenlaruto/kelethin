// Playing the sound of a movie (srs/audioDec): the sound processor plays a buffer that the decoder fills. The structure is partial.
#include "../ptrint.h"
#include "sifdma.h"

extern "C" {

int sceSdRemote(int mode, int function, ...);
void FlushCache(int mode);
unsigned int sceSifSetDma(sceSifDmaData *data, int count);
int sceSifDmaStat(unsigned int id);

struct AudioDec {
    int state;                  // 0x00
    char spuHeader[4];          // 0x04
    int headerSize;             // 0x08
    int type;                   // 0x0C
    int rate;                   // 0x10
    int channels;               // 0x14
    int interleaveSize;         // 0x18
    int interleaveStart;        // 0x1C
    int interleaveEnd;          // 0x20
    char dataHeader[4];         // 0x24
    int dataSize;               // 0x28
    int headerCount;            // 0x2C
    unsigned char *data;        // 0x30
    int put;                    // 0x34
    int count;                  // 0x38
    int size;                   // 0x3C
    int totalBytes;             // 0x40
    ptrint iopBuffer;           // 0x44
    int iopBufferSize;          // 0x48
    int iopLastPosition;        // 0x4C
    int iopPausePosition;       // 0x50
    int iopBytes;               // 0x54
    ptrint iopZeros;            // 0x58
    int f5C;
};

void changeMasterVolume(unsigned int volume);
int changeInputVolume(unsigned int volume);

int sendToIOP(void *to, void *from, int size);
int printf(const char *format, ...);
void *memset(void *p, int c, __SIZE_TYPE__ size);

int audioDecDelete(AudioDec *decoder)
{
    changeMasterVolume(0);
    return 1;
}

int audioDecIsPreset(AudioDec *decoder)
{
    return decoder->iopBytes >= decoder->iopBufferSize;
}

void audioDecStart(AudioDec *decoder)
{
    changeInputVolume(0x7FFF);
    sceSdRemote(1, 0x80E0, 0, 0x13, decoder->iopBuffer, (decoder->iopBufferSize / 1024) * 1024,
                decoder->iopBuffer + decoder->iopPausePosition);
    decoder->state = 2;
}

int audioDecPause(AudioDec *decoder)
{
    decoder->state = 3;
    changeInputVolume(0);
    decoder->iopPausePosition = (int)((sceSdRemote(1, 0x80E0, 0, 2, 0, 0) & 0x00FFFFFF) - decoder->iopBuffer);
    return sceSdRemote(1, 0x80D0, 0, 0, decoder->iopZeros, 0x4000, decoder->f5C);
}

void audioDecResume(AudioDec *decoder)
{
    changeInputVolume(0x7FFF);
    sceSdRemote(1, 0x80E0, 0, 0x13, decoder->iopBuffer, (decoder->iopBufferSize / 1024) * 1024,
                decoder->iopBuffer + decoder->iopPausePosition);
    decoder->state = 2;
}

int audioDecCreate(AudioDec *decoder, unsigned char *data, int size, ptrint iopBuffer, int iopBufferSize, unsigned char *zeros, ptrint iopZeros, int zerosSize)
{
    decoder->state = 0;
    decoder->iopBufferSize = iopBufferSize;
    decoder->iopBuffer = iopBuffer;
    decoder->iopZeros = iopZeros;
    decoder->data = data;
    decoder->size = size;
    decoder->f5C = zerosSize;
    decoder->headerCount = 0;
    decoder->put = 0;
    decoder->count = 0;
    decoder->totalBytes = 0;
    decoder->iopBytes = 0;
    decoder->iopLastPosition = 0;
    decoder->iopPausePosition = 0;
    memset(zeros, 0, zerosSize);
    sendToIOP((void *)decoder->iopZeros, zeros, zerosSize);
    changeMasterVolume(0x3FFF);
    return 1;
}

void audioDecReset(AudioDec *decoder)
{
    audioDecPause(decoder);
    decoder->state = 0;
    decoder->headerCount = 0;
    decoder->put = 0;
    decoder->count = 0;
    decoder->totalBytes = 0;
    decoder->iopBytes = 0;
    decoder->iopLastPosition = 0;
    decoder->iopPausePosition = 0;
}

// Where the next bytes go: into the header, or into one or two pieces of the ring.
void audioDecBeginPut(AudioDec *decoder, unsigned char **first, int *firstSize, unsigned char **second, int *secondSize)
{
    if (decoder->state == 0) {
        *first = (unsigned char *)decoder->spuHeader + decoder->headerCount;
        *firstSize = 40 - decoder->headerCount;
        *second = decoder->data;
        *secondSize = decoder->size;
        return;
    }
    int free = decoder->size - decoder->count;
    int behind = decoder->size - decoder->put;
    if (behind >= free) {
        *first = decoder->data + decoder->put;
        *firstSize = free;
        *second = 0;
        *secondSize = 0;
    } else {
        *first = decoder->data + decoder->put;
        *firstSize = behind;
        *second = decoder->data;
        *secondSize = free - (decoder->size - decoder->put);
    }
}

void audioDecEndPut(AudioDec *decoder, unsigned int size)
{
    if (decoder->state == 0) {
        unsigned int header = size < 40 - decoder->headerCount ? size : 40 - decoder->headerCount;
        decoder->headerCount += header;
        size -= header;
        if ((unsigned int)decoder->headerCount >= 40) {
            decoder->state = 1;
            printf("-------- audio information --------------------\n");
            printf("[%c%c%c%c]\n"
                   "header size:                            %d\n"
                   "type(0:PCM big, 1:PCM little, 2:ADPCM): %d\n"
                   "sampling rate:                          %dHz\n"
                   "channels:                               %d\n"
                   "interleave size:                        %d\n"
                   "interleave start block address:         %d\n"
                   "interleave end block address:           %d\n",
                   decoder->spuHeader[0], decoder->spuHeader[1], decoder->spuHeader[2], decoder->spuHeader[3], decoder->headerSize, decoder->type, decoder->rate,
                   decoder->channels, decoder->interleaveSize, decoder->interleaveStart, decoder->interleaveEnd);
            printf("[%c%c%c%c]\n"
                   "data size:                              %d\n",
                   decoder->dataHeader[0], decoder->dataHeader[1], decoder->dataHeader[2], decoder->dataHeader[3], decoder->dataSize);
        }
    }
    decoder->put = (int)(decoder->put + size) % decoder->size;
    decoder->count += size;
    decoder->totalBytes += size;
}

void iopGetArea(ptrint *first, int *firstSize, ptrint *second, int *secondSize, AudioDec *decoder, int position);
int sendToIOP2area(ptrint to1, int room1, ptrint to2, int room2, unsigned char *from1, int size1, unsigned char *from2, int size2);

// What the ring holds goes to the sound processor, in blocks of 1024.
int audioDecSendToIOP(AudioDec *decoder)
{
    ptrint to1;
    int room1;
    ptrint to2;
    int room2;
    int sent = 0;
    switch (decoder->state) {
    case 0:
        return 0;
    case 1:
        to1 = decoder->iopBuffer + decoder->iopBytes % decoder->iopBufferSize;
        room1 = decoder->iopBufferSize - decoder->iopBytes;
        to2 = 0;
        room2 = 0;
        break;
    case 2: {
        int position = (int)((sceSdRemote(1, 0x8100, 0) & 0xFFFFFF) - decoder->iopBuffer);
        iopGetArea(&to1, &room1, &to2, &room2, decoder, position);
        break;
    }
    case 3:
        return 0;
    }
    int start = (decoder->put - decoder->count + decoder->size) % decoder->size;
    int ready = decoder->count / 1024 * 1024;
    unsigned char *from1 = decoder->data + start;
    int size1 = decoder->size - start < ready ? decoder->size - start : ready;
    unsigned char *from2 = decoder->data;
    int size2 = ready - size1;
    if (room1 + room2 >= 1024 && size1 + size2 >= 1024)
        sent = sendToIOP2area(to1, room1, to2, room2, from1, size1, from2, size2);
    decoder->count -= sent;
    decoder->iopBytes += sent;
    decoder->iopLastPosition = (decoder->iopLastPosition + sent) % decoder->iopBufferSize;
    return sent;
}

// The free part of the ring on the other side, in blocks of 1024 bytes.
void iopGetArea(ptrint *first, int *firstSize, ptrint *second, int *secondSize, AudioDec *decoder, int position)
{
    int size = (position + decoder->iopBufferSize - decoder->iopLastPosition - 1024) % decoder->iopBufferSize;
    int behind = decoder->iopBufferSize - decoder->iopLastPosition;
    if ((unsigned int)(position - decoder->iopLastPosition) < 1024) {
        *first = decoder->iopBuffer;
        *firstSize = 0;
        *second = decoder->iopBuffer;
        *secondSize = 0;
        return;
    }
    size = size / 1024 * 1024;
    if (behind >= size) {
        *first = decoder->iopBuffer + decoder->iopLastPosition;
        *firstSize = size;
        *second = 0;
        *secondSize = 0;
    } else {
        *first = decoder->iopBuffer + decoder->iopLastPosition;
        *firstSize = decoder->iopBufferSize - decoder->iopLastPosition;
        *second = decoder->iopBuffer;
        *secondSize = size - (decoder->iopBufferSize - decoder->iopLastPosition);
    }
}

// Two pieces into two places, as far as they have room. Gives back how much was sent.
int sendToIOP2area(ptrint to1, int room1, ptrint to2, int room2, unsigned char *from1, int size1, unsigned char *from2, int size2)
{
    if (size1 + size2 > room1 + room2) {
        int over = size1 + size2 - (room1 + room2);
        if (over >= size2) {
            over -= size2;
            size1 -= over;
            size2 = 0;
        } else {
            size2 -= over;
        }
    }
    if (size1 >= room1) {
        sendToIOP((void *)to1, from1, room1);
        sendToIOP((void *)to2, from1 + room1, size1 - room1);
        sendToIOP((void *)(to2 + size1 - room1), from2, size2);
    } else {
        if (size2 >= room1 - size1) {
            sendToIOP((void *)to1, from1, size1);
            sendToIOP((void *)(to1 + size1), from2, room1 - size1);
            sendToIOP((void *)to2, from2 + room1 - size1, size2 - (room1 - size1));
        } else {
            sendToIOP((void *)to1, from1, size1);
            sendToIOP((void *)(to1 + size1), from2, size2);
        }
    }
    return size1 + size2;
}

// PC64: the sound processor and its memory (all addresses with iop in their name) are the PS2's.
int sendToIOP(void *to, void *from, int size)
{
    sceSifDmaData transfer;
    if (size <= 0)
        return 0;
    transfer.data = from;
    transfer.address = to;
    transfer.size = size;
    transfer.mode = 0;
    FlushCache(0);
    unsigned int id = sceSifSetDma(&transfer, 1);
    while (sceSifDmaStat(id) >= 0)
        ;
    return size;
}

void changeMasterVolume(unsigned int volume)
{
    for (int core = 0; core < 2; core++) {
        sceSdRemote(1, 0x8010, core | 0x0980, volume);
        sceSdRemote(1, 0x8010, core | 0x0A80, volume);
    }
}

int changeInputVolume(unsigned int volume)
{
    sceSdRemote(1, 0x8010, 0x0F80, volume);
    return sceSdRemote(1, 0x8010, 0x1080, volume);
}

}
