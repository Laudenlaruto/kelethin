// VIObjFile: the objects of a file, one inside the other. The classes are partial.
#include "vifile.h"
#include "viobjfile.h"

void VIBufferSwap(int size, unsigned char *data);
extern const int VIEndian;

// what stands before each object
struct Head {
    unsigned short type;        // 0x00
    unsigned short version;     // 0x02
    unsigned int size;          // 0x04
    unsigned int children;      // 0x08
};

int VIObjFile::WriteBegin(unsigned short type, unsigned short version, unsigned long &at)
{
    if (canWrite && !readingObject) {
        if (current == 9)
            return -1;
        if (current != -1 && chunk[current].size && !chunk[current].numObjects)
            return -1;
        if (!(mode == WRITE || mode == APPEND))
            file.Seek(0, VIFile::SEEK_FROM_END);
        current++;
        chunk[current].type = type;
        chunk[current].version = version;
        chunk[current].size = 0;
        chunk[current].numObjects = 0;
        chunk[current].position = file.Tell();
        at = chunk[current].position;
        if (VIEndian != 1) {
            VIBufferSwap(2, (unsigned char *)&chunk[current].type);
            VIBufferSwap(2, (unsigned char *)&chunk[current].version);
            VIBufferSwap(4, (unsigned char *)&chunk[current].size);
            VIBufferSwap(4, (unsigned char *)&chunk[current].numObjects);
        }
        do {} while (0);            // a debug macro that is empty here
        file.Write(&chunk[current], 12);
        if (VIEndian != 1) {
            VIBufferSwap(2, (unsigned char *)&chunk[current].type);
            VIBufferSwap(2, (unsigned char *)&chunk[current].version);
            VIBufferSwap(4, (unsigned char *)&chunk[current].size);
            VIBufferSwap(4, (unsigned char *)&chunk[current].numObjects);
        }
        writing = 1;
        if (current == 0)
            inDirectory = 1;
        writingObject = 1;
        return 0;
    }
    return -1;
}

int VIObjFile::WriteEnd(unsigned int &size)
{
    if (writingObject) {
        long end = file.Tell();
        file.Seek(chunk[current].position + 4, VIFile::SEEK_BEGIN);
        size = chunk[current].size + 12;
        if (VIEndian != 1) {
            VIBufferSwap(4, (unsigned char *)&chunk[current].size);
            VIBufferSwap(4, (unsigned char *)&chunk[current].numObjects);
        }
        file.Write(&chunk[current].size, 8);
        if (VIEndian != 1) {
            VIBufferSwap(4, (unsigned char *)&chunk[current].size);
            VIBufferSwap(4, (unsigned char *)&chunk[current].numObjects);
        }
        file.Seek(end, VIFile::SEEK_BEGIN);
        current--;
        if (current == -1) {
            writingObject = 0;
            header.numObjects++;
        } else {
            chunk[current].size += chunk[current + 1].size;
            chunk[current].size += 12;
            chunk[current].numObjects++;
        }
        writing = 0;
        return 0;
    }
    return -1;
}

int VIObjFile::ReadBegin(unsigned short &type, unsigned short &version, unsigned long &at, unsigned int &size)
{
    if (canRead && !writingObject) {
        if (current == 9)
            return -1;
        if (file.Eof())
            return -1;
        if (current >= 0 && (!chunk[current].numObjects || !chunk[current].remaining))
            return -1;
        chunk[current + 1].position = file.Tell();
        at = chunk[current + 1].position;
        if (file.Read(&chunk[current + 1], 12) < 0)
            return -1;
        current++;
        if (VIEndian != 1) {
            VIBufferSwap(2, (unsigned char *)&chunk[current].type);
            VIBufferSwap(2, (unsigned char *)&chunk[current].version);
            VIBufferSwap(4, (unsigned char *)&chunk[current].size);
            VIBufferSwap(4, (unsigned char *)&chunk[current].numObjects);
        }
        size = chunk[current].size + 12;
        chunk[current].remaining = chunk[current].size;
        if (file.Eof())
            return -1;
        readingObject = 1;
        reading = chunk[current].numObjects == 0;
        type = chunk[current].type;
        version = chunk[current].version;
        return 0;
    }
    return -1;
}

int VIObjFile::Copy(VIObjFile &from, unsigned long &at, unsigned int &size)
{
    if (!canWrite || readingObject)
        return -1;
    if (!from.canRead || from.writingObject)
        return -1;
    if (current != -1 && chunk[current].size && !chunk[current].numObjects)
        return -1;
    unsigned char *buffer = new unsigned char[4096];
    if (!buffer)
        return -1;
    if (!(mode == WRITE || mode == APPEND))
        file.Seek(0, VIFile::SEEK_FROM_END);
    at = file.Tell();
    Head head;
    if (from.file.Read(&head, sizeof(head)) < 0)
        return -1;
    file.Write(&head, sizeof(head));
    if (current == -1)
        inDirectory = 1;
    if (VIEndian != 1) {
        VIBufferSwap(2, (unsigned char *)&head.type);
        VIBufferSwap(2, (unsigned char *)&head.version);
        VIBufferSwap(4, (unsigned char *)&head.size);
        VIBufferSwap(4, (unsigned char *)&head.children);
    }
    size = head.size + sizeof(head);
    unsigned long left = head.size;
    while (left >= 4096) {
        left -= 4096;
        from.file.Read(buffer, 4096);
        file.Write(buffer, 4096);
    }
    if (left) {
        from.file.Read(buffer, left);
        file.Write(buffer, left);
    }
    if (from.current >= 0) {
        from.chunk[from.current].remaining -= head.size;
        from.chunk[from.current].remaining -= sizeof(head);
    }
    if (current == -1) {
        header.numObjects++;
    } else {
        chunk[current].size += head.size;
        chunk[current].size += sizeof(head);
        chunk[current].numObjects++;
    }
    delete[] buffer;
    return 0;
}

int VIObjFile::Copy(VIObjFile &from, unsigned long position, unsigned long &at, unsigned int &size)
{
    if (!canWrite || readingObject)
        return -1;
    if (!from.canRead || from.writingObject)
        return -1;
    if (current != -1 && chunk[current].size && !chunk[current].numObjects)
        return -1;
    unsigned char *buffer = new unsigned char[4096];
    if (!buffer)
        return -1;
    from.current = -1;
    if (from.file.Seek(position, VIFile::SEEK_BEGIN) < 0)
        return -1;
    if (!(mode == WRITE || mode == APPEND))
        file.Seek(0, VIFile::SEEK_FROM_END);
    at = file.Tell();
    Head head;
    if (from.file.Read(&head, sizeof(head)) < 0)
        return -1;
    file.Write(&head, sizeof(head));
    if (current == -1)
        inDirectory = 1;
    if (VIEndian != 1) {
        VIBufferSwap(2, (unsigned char *)&head.type);
        VIBufferSwap(2, (unsigned char *)&head.version);
        VIBufferSwap(4, (unsigned char *)&head.size);
        VIBufferSwap(4, (unsigned char *)&head.children);
    }
    unsigned long left = head.size;
    while (left >= 4096) {
        left -= 4096;
        from.file.Read(buffer, 4096);
        file.Write(buffer, 4096);
    }
    if (left) {
        from.file.Read(buffer, left);
        file.Write(buffer, left);
    }
    if (current == -1) {
        header.numObjects++;
    } else {
        chunk[current].size += head.size;
        chunk[current].size += sizeof(head);
        chunk[current].numObjects++;
    }
    delete[] buffer;
    return 0;
}
