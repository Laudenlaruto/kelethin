// VICSFFile: taking a packed file apart in the memory, and the objects in it.
#include "vicsffile.h"

extern "C" int uncompress(void *to, unsigned int *size, const void *from, unsigned int packedSize);
extern const int VIEndian;
#ifndef FAYDARK_PC
void *operator new(__SIZE_TYPE__ size) throw();
#endif

int VICSFFile::Parse(VIFile &file, VIESFParse &parse, VIScene &scene)
{
    int count;
    VIFile::MemSegm *segments = 0;
    VIObjFile object;
    if (Decompress(file, count, &segments) < 0)
        return -1;
    Progress();
    long size = 0;
    int i;
    for (i = 0; i < count; i++)
        size += segments[i].size;
    if (object.Open(count, segments, size, VIObjFile::READ) < 0)
        return -1;
    if (parse.Parse(object, scene) < 0)
        return -1;
    for (i = 0; i < count; i++)
        delete segments[i].data;
    if (segments)
        delete[] segments;
    segments = 0;
    return 0;
}

int VICSFFile::Decompress(VIFile &file, int &count, VIFile::MemSegm **segments)
{
    VICSFHeader header;
    if (file.Read(&header, sizeof(header)) < 0)
        return -1;
    if (VIEndian != 1)
        header.Swap();
    if (header.magic != 0x46534543)
        return -1;
    Progress();
    count = header.numChunks;
    *segments = new VIFile::MemSegm[count];
    if (!*segments)
        return -1;
    char *packed = new char[header.largest];
    if (!packed)
        return -1;
    if (file.Seek(header.offset, VIFile::SEEK_BEGIN) < 0)
        return -1;
    for (int i = 0; i < count; i++) {
        VICSFChunk chunk;
        if (file.Read(&chunk, sizeof(chunk)) < 0)
            return -1;
        if (VIEndian != 1)
            chunk.Swap();
        if (file.Read(packed, chunk.packedSize) < 0)
            return -1;
        Progress();
        (*segments)[i].size = chunk.size;
        (*segments)[i].data = new char[(*segments)[i].size];
        if (!(*segments)[i].data)
            return -1;
        unsigned int size = chunk.size;
        if (uncompress((*segments)[i].data, &size, packed, chunk.packedSize) != 0)
            return -1;
        if (size != chunk.size)
            return -1;
        Progress();
    }
    if (packed)
        delete[] packed;
    return 0;
}
