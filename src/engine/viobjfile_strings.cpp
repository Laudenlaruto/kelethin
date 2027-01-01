// VIObjFile: its header, objects in memory, strings, and the end of an object.
#include "vifile.h"
#include "viobjfile.h"

extern "C" __SIZE_TYPE__ strlen(const char *s);

extern int VIEndian[];
void VIBufferSwap(int size, unsigned char *data);

static inline void SwapHeader(VIObjFile &file, int endian)
{
    if (endian != 1) {
        VIBufferSwap(4, (unsigned char *)&file.header.magic);
        VIBufferSwap(4, (unsigned char *)&file.header.numObjects);
        VIBufferSwap(4, (unsigned char *)&file.header.fileType);
        VIBufferSwap(8, (unsigned char *)&file.header.first);
        VIBufferSwap(8, (unsigned char *)&file.header.directory);
    }
}

int VIObjFile::WriteFileHeader(int restore)
{
    long position = file.Tell();
    if (position)
        file.Seek(0, VIFile::SEEK_BEGIN);
    int endian = VIEndian[0];
    SwapHeader(*this, endian);
    file.Write(&header, sizeof(header));
    SwapHeader(*this, endian);
    if (restore)
        file.Seek(position, VIFile::SEEK_BEGIN);
    return 0;
}

int VIObjFile::ReadFileHeader(int restore)
{
    long position = file.Tell();
    if (position)
        file.Seek(0, VIFile::SEEK_BEGIN);
    file.Read(&header, sizeof(header));
    SwapHeader(*this, VIEndian[0]);
    if (restore)
        file.Seek(position, VIFile::SEEK_BEGIN);
    return 0;
}

// Skips what is left of the object.
int VIObjFile::ReadEnd()
{
    if (readingObject) {
        if (chunk[current].remaining > 0) {
            file.Seek(chunk[current].remaining, VIFile::SEEK_CURRENT);
            chunk[current].remaining = 0;
        }
        current--;
        if (current < 0) {
            readingObject = 0;
        } else {
            chunk[current].remaining -= chunk[current + 1].size;
            chunk[current].remaining -= 12;
        }
        reading = 0;
        return 0;
    }
    return -1;
}

int VIObjFile::OpenObject(const void *data, unsigned int size)
{
    if (open)
        Close();
    if (file.Open(data, size, 33, size) < 0)
        return -1;
    open = 1;
    mode = READ;
    header.numObjects = 1;
    header.fileType = 0;
    header.unknownC = 0;
    canWrite = 0;
    reading = 0;
    writing = 0;
    header.magic = 0x4F424A46;
    header.first = 32;
    header.directory = -1;
    canRead = 1;
    inDirectory = 0;
    return 0;
}

int VIObjFile::WriteString(const char *text)
{
    if (writing) {
        unsigned short length = strlen(text);
        if (VIEndian[0] != 1)
            VIBufferSwap(2, (unsigned char *)&length);
        file.Write(&length, 2);
        chunk[current].size += 2;
        file.Write(text, length);
        chunk[current].size += length;
        return 0;
    }
    return -1;
}

int VIObjFile::ReadDirBegin(unsigned short &type, unsigned short &version)
{
    if (canRead && !writingObject && !readingObject && header.directory != -1) {
        unsigned long position;
        unsigned int size;
        current = -1;
        file.Seek(header.directory, VIFile::SEEK_BEGIN);
        int result = ReadBegin(type, version, position, size) < 0 ? -1 : 0;
        if (result >= 0)
            return 0;
    }
    return -1;
}

int VIObjFile::ReadStringLength(unsigned short &length)
{
    int result;
    if (reading && chunk[current].remaining >= 2) {
        file.Read(&length, 2);
        if (VIEndian[0] != 1)
            VIBufferSwap(2, (unsigned char *)&length);
        chunk[current].remaining -= 2;
        result = 0;
    } else {
        result = -1;
    }
    return result;
}

int VIObjFile::ReadStringBody(char *text, unsigned short length)
{
    if (reading && chunk[current].remaining >= length) {
        file.Read(text, length);
        text[length] = 0;
        chunk[current].remaining -= length;
        return 0;
    }
    return -1;
}

int VIObjFile::ReadStringBody(char *text, unsigned short length, unsigned short space)
{
    if (reading && chunk[current].remaining >= length) {
        if (length > space - 1) {
            file.Read(text, space - 1);
            file.Seek(length - space + 1, VIFile::SEEK_CURRENT);
            text[space - 1] = 0;
        } else {
            file.Read(text, length);
            text[length] = 0;
        }
        chunk[current].remaining -= length;
        return 0;
    }
    return -1;
}
