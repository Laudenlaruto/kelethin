// The order of the bytes in a number.

enum { ENDIAN_LITTLE = 1, ENDIAN_BIG = 2 };

static int GetEndian()
{
    int one = 1;
    return *(char *)&one == 1 ? ENDIAN_LITTLE : ENDIAN_BIG;
}

extern const int VIEndian = GetEndian();

void VIBufferSwap(int size, unsigned char *data)
{
    for (int i = 0; i < size >> 1; i++) {
        unsigned char low = data[i];
        data[i] = data[size - i - 1];
        data[size - i - 1] = low;
    }
}
