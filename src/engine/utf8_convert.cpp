// UTF-8 text to UTF-16, and comparing it.

extern signed char UTF8_charSizeArray[16];
int UTF8_chricmp(char *a, char *b);

// The bytes of a character: four bits of a first byte that has its top bit set tell it.
inline int UTF8_size(const char *s)
{
    unsigned char c = *s;
    if (!(c & 0x80))
        return 1;
    return UTF8_charSizeArray[(c & 0x3C) >> 2];
}

int UTF8_convertToUTF16(const char *from, unsigned short *to, int size)
{
    int count = 0;
    while (*from && count < size) {
        int length = UTF8_size(from);
        const unsigned char *s = (const unsigned char *)from;
        if (length == 1)
            *to = *from;
        else if (length == 2)
            *to = ((s[0] & 0x1F) << 6) + (s[1] & 0x3F);
        else if (length == 3)
            *to = ((s[0] & 0xF) << 12) + ((s[1] & 0x3F) << 6) + (s[2] & 0x3F);
        from += length;
        to++;
        count++;
    }
    *to = 0;
    return count;
}

int UTF8_strnicmp(char *a, char *b, int size)
{
    int result = 0;
    for (int i = 0; i < size; i++) {
        if (result)
            break;
        result = UTF8_chricmp(a, b);
        if (*a == 0 || *b == 0)
            break;
        a += UTF8_size(a);
        b += UTF8_size(b);
    }
    return result;
}

int UTF8_convertCharToUTF16(const char *from, unsigned short *to)
{
    int length = UTF8_size(from);
    const unsigned char *s = (const unsigned char *)from;
    if (length == 1)
        *to = *from;
    else if (length == 2)
        *to = ((s[0] & 0x1F) << 6) + (s[1] & 0x3F);
    else if (length == 3)
        *to = ((s[0] & 0xF) << 12) + ((s[1] & 0x3F) << 6) + (s[2] & 0x3F);
    return length;
}
