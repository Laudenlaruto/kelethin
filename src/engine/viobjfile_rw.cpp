// Typed read and write members of srs/VIObjFile. The classes are partial: only the members
// these functions touch.
#include "vifile.h"
#include "viobjfile.h"

extern int VIEndian[];
void VIBufferSwap(int, unsigned char *);

int VIObjFile::Write(char value)
{
    if (writing) {
        file.Write(&value, 1);
        chunk[current].size += 1;
        return 0;
    }
    return -1;
}

int VIObjFile::Write(signed char value)
{
    if (writing) {
        file.Write(&value, 1);
        chunk[current].size += 1;
        return 0;
    }
    return -1;
}

int VIObjFile::Write(unsigned char value)
{
    if (writing) {
        file.Write(&value, 1);
        chunk[current].size += 1;
        return 0;
    }
    return -1;
}

int VIObjFile::Write(short value)
{
    if (writing) {
        if (VIEndian[0] != 1) {
            VIBufferSwap(2, (unsigned char *)&value);
        }
        file.Write(&value, 2);
        chunk[current].size += 2;
        return 0;
    }
    return -1;
}

int VIObjFile::Write(unsigned short value)
{
    if (writing) {
        if (VIEndian[0] != 1) {
            VIBufferSwap(2, (unsigned char *)&value);
        }
        file.Write(&value, 2);
        chunk[current].size += 2;
        return 0;
    }
    return -1;
}

int VIObjFile::Write(int value)
{
    if (writing) {
        if (VIEndian[0] != 1) {
            VIBufferSwap(4, (unsigned char *)&value);
        }
        file.Write(&value, 4);
        chunk[current].size += 4;
        return 0;
    }
    return -1;
}

int VIObjFile::Write(unsigned int value)
{
    if (writing) {
        if (VIEndian[0] != 1) {
            VIBufferSwap(4, (unsigned char *)&value);
        }
        file.Write(&value, 4);
        chunk[current].size += 4;
        return 0;
    }
    return -1;
}

int VIObjFile::Write(long value)
{
    if (writing) {
        if (VIEndian[0] != 1) {
            VIBufferSwap(8, (unsigned char *)&value);
        }
        file.Write(&value, 8);
        chunk[current].size += 8;
        return 0;
    }
    return -1;
}

int VIObjFile::Write(unsigned long value)
{
    if (writing) {
        if (VIEndian[0] != 1) {
            VIBufferSwap(8, (unsigned char *)&value);
        }
        file.Write(&value, 8);
        chunk[current].size += 8;
        return 0;
    }
    return -1;
}

int VIObjFile::Write(float value)
{
    if (writing) {
        if (VIEndian[0] != 1) {
            VIBufferSwap(4, (unsigned char *)&value);
        }
        file.Write(&value, 4);
        chunk[current].size += 4;
        return 0;
    }
    return -1;
}

int VIObjFile::Write(double value)
{
    if (writing) {
        if (VIEndian[0] != 1) {
            VIBufferSwap(8, (unsigned char *)&value);
        }
        file.Write(&value, 8);
        chunk[current].size += 8;
        return 0;
    }
    return -1;
}

int VIObjFile::Write(const unsigned char *buffer, int size)
{
    if (writing) {
        file.Write(buffer, size);
        chunk[current].size += size;
        return 0;
    }
    return -1;
}

int VIObjFile::Read(char &value)
{
    if (reading && chunk[current].remaining >= 1) {
        file.Read(&value, 1);
        chunk[current].remaining -= 1;
        return 0;
    }
    return -1;
}

int VIObjFile::Read(signed char &value)
{
    if (reading && chunk[current].remaining >= 1) {
        file.Read(&value, 1);
        chunk[current].remaining -= 1;
        return 0;
    }
    return -1;
}

int VIObjFile::Read(unsigned char &value)
{
    if (reading && chunk[current].remaining >= 1) {
        file.Read(&value, 1);
        chunk[current].remaining -= 1;
        return 0;
    }
    return -1;
}

int VIObjFile::Read(short &value)
{
    if (reading && chunk[current].remaining >= 2) {
        file.Read(&value, 2);
        if (VIEndian[0] != 1) {
            VIBufferSwap(2, (unsigned char *)&value);
        }
        chunk[current].remaining -= 2;
        return 0;
    }
    return -1;
}

int VIObjFile::Read(unsigned short &value)
{
    if (reading && chunk[current].remaining >= 2) {
        file.Read(&value, 2);
        if (VIEndian[0] != 1) {
            VIBufferSwap(2, (unsigned char *)&value);
        }
        chunk[current].remaining -= 2;
        return 0;
    }
    return -1;
}

int VIObjFile::Read(int &value)
{
    if (reading && chunk[current].remaining >= 4) {
        file.Read(&value, 4);
        if (VIEndian[0] != 1) {
            VIBufferSwap(4, (unsigned char *)&value);
        }
        chunk[current].remaining -= 4;
        return 0;
    }
    return -1;
}

int VIObjFile::Read(unsigned int &value)
{
    if (reading && chunk[current].remaining >= 4) {
        file.Read(&value, 4);
        if (VIEndian[0] != 1) {
            VIBufferSwap(4, (unsigned char *)&value);
        }
        chunk[current].remaining -= 4;
        return 0;
    }
    return -1;
}

int VIObjFile::Read(long &value)
{
    if (reading && chunk[current].remaining >= 8) {
        file.Read(&value, 8);
        if (VIEndian[0] != 1) {
            VIBufferSwap(8, (unsigned char *)&value);
        }
        chunk[current].remaining -= 8;
        return 0;
    }
    return -1;
}

int VIObjFile::Read(unsigned long &value)
{
    if (reading && chunk[current].remaining >= 8) {
        file.Read(&value, 8);
        if (VIEndian[0] != 1) {
            VIBufferSwap(8, (unsigned char *)&value);
        }
        chunk[current].remaining -= 8;
        return 0;
    }
    return -1;
}

int VIObjFile::Read(float &value)
{
    if (reading && chunk[current].remaining >= 4) {
        file.Read(&value, 4);
        if (VIEndian[0] != 1) {
            VIBufferSwap(4, (unsigned char *)&value);
        }
        chunk[current].remaining -= 4;
        return 0;
    }
    return -1;
}

int VIObjFile::Read(double &value)
{
    if (reading && chunk[current].remaining >= 8) {
        file.Read(&value, 8);
        if (VIEndian[0] != 1) {
            VIBufferSwap(8, (unsigned char *)&value);
        }
        chunk[current].remaining -= 8;
        return 0;
    }
    return -1;
}

int VIObjFile::Read(unsigned char *buffer, int size)
{
    if (reading && chunk[current].remaining >= size) {
        file.Read(buffer, size);
        chunk[current].remaining -= size;
        return 0;
    }
    return -1;
}
