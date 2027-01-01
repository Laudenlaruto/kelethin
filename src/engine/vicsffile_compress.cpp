// VICSFFile::Compress: a file cut into chunks of 256 KB that zlib packs one by one.
#include "vicsffile.h"

extern const int VIEndian;
extern "C" int compress2(unsigned char *to, unsigned int *toSize, const unsigned char *from, unsigned int size, int level);

int VICSFFile::Compress(const char *fromName, const char *toName)
{
    VIFile from;
    VIFile to;
    VICSFHeader header;
    unsigned int packed;
    int i;

    if (from.Open(fromName, 0x21) < 0)
        return -1;
    if (from.Seek(0, VIFile::SEEK_FROM_END) < 0)
        return -1;
    unsigned int size = from.Tell();
    unsigned char *data = new unsigned char[size];
    if (!data)
        return -1;
    if (from.Seek(0, VIFile::SEEK_BEGIN) < 0)
        return -1;
    if (from.Read(data, size) < 0)
        return -1;
    if (from.Close() < 0)
        return -1;
    header.numChunks = size / 0x40000;
    if (size % 0x40000)
        header.numChunks++;
    VICSFChunk *chunks = new VICSFChunk[header.numChunks];
    if (!chunks)
        return -1;
    unsigned char **buffers = new unsigned char *[header.numChunks];
    if (!buffers)
        return -1;
    long left = size;
    header.packedSize = 0;
    header.size = left;
    header.largest = 0;
    unsigned char *next = data;
    for (i = 0; i < header.numChunks; i++) {
        int count = left > 0x40000 ? 0x40000 : left;
        left -= count;
        packed = count + (count >> 1);
        buffers[i] = new unsigned char[packed];
        if (!buffers[i])
            return -1;
        if (compress2(buffers[i], &packed, next, count, 9) != 0)
            return -1;
        next += count;
        chunks[i].size = count;
        chunks[i].packedSize = packed;
        header.packedSize += packed;
        header.largest = header.largest < (int)packed ? packed : header.largest;
    }
    if (data)
        delete[] data;
    if (from.Close() < 0)
        return -1;
    header.magic = 0x46534543;
    header.offset = sizeof(VICSFHeader);
    if (to.Open(toName, 0x2A) < 0)
        return -1;
    if (VIEndian != 1)
        header.Swap();
    if (to.Write(&header, sizeof(VICSFHeader)) < 0)
        return -1;
    if (VIEndian != 1)
        header.Swap();
    for (i = 0; i < header.numChunks; i++) {
        if (VIEndian != 1)
            chunks[i].Swap();
        if (to.Write(&chunks[i], sizeof(VICSFChunk)) < 0)
            return -1;
        if (to.Write(buffers[i], chunks[i].packedSize) < 0)
            return -1;
        if (VIEndian != 1)
            chunks[i].Swap();
    }
    for (i = 0; i < header.numChunks; i++) {
        if (buffers[i])
            delete[] buffers[i];
    }
    if (chunks)
        delete[] chunks;
    if (buffers)
        delete[] buffers;
    if (to.Close() < 0)
        return -1;
    return 0;
}
