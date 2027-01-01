// VICSFFile: a file whose objects are packed in chunks (srs/VICSFFile).
#ifndef VICSFFILE_H
#define VICSFFILE_H

#include "viesfparse.h"

void VIBufferSwap(int size, unsigned char *data);

struct VICSFHeader {
    unsigned int magic;         // 0x00: CESF
    int numChunks;              // 0x04
    unsigned long packedSize;   // 0x08
    unsigned long size;         // 0x10
    unsigned long offset;       // 0x18: of the table of the chunks
    int largest;                // 0x20: packed chunk

    void Swap()
    {
        VIBufferSwap(4, (unsigned char *)&magic);
        VIBufferSwap(4, (unsigned char *)&numChunks);
        VIBufferSwap(8, (unsigned char *)&packedSize);
        VIBufferSwap(8, (unsigned char *)&size);
        VIBufferSwap(8, (unsigned char *)&offset);
        VIBufferSwap(4, (unsigned char *)&largest);
    }
};

struct VICSFChunk {
    int packedSize;             // 0x00
    int size;                   // 0x04

    void Swap()
    {
        VIBufferSwap(4, (unsigned char *)&packedSize);
        VIBufferSwap(4, (unsigned char *)&size);
    }
};

class VICSFFile {
public:
    VICSFFile();
    int Compress(const char *fromName, const char *toName);
    int Parse(VIFile &file, VIESFParse &parse, VIScene &scene);
    int Parse(const char *name, VIESFParse &parse, VIScene &scene);
    int Parse(void *data, long size, VIESFParse &parse, VIScene &scene);
    int Decompress(VIFile &file, int &count, VIFile::MemSegm **segments);
    void SetProgressCallback(void (*newCallback)(void *), void *newContext);
    void Progress()
    {
        if (callback)
            callback(context);
    }

    void (*callback)(void *);   // 0x00
    void *context;              // 0x04
};

#endif
