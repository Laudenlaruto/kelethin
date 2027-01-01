// UTF-8 string helpers.

typedef __SIZE_TYPE__ size_t;
extern "C" size_t strlen(const char* s);
extern "C" char* strstr(const char* s, const char* find);
extern "C" int strcmp(const char* a, const char* b);
extern "C" int strncmp(const char* a, const char* b, size_t n);
extern "C" void* memcpy(void* dst, const void* src, size_t n);

// Length of a sequence, indexed by bits 2-5 of its lead byte.
extern char UTF8_charSizeArray[16];

inline int sequenceSize(const char* s)
{
    unsigned char c = *s;
    if (!(c & 0x80))
        return 1;
    return UTF8_charSizeArray[(c & 0x3C) >> 2];
}

int UTF8_chrcmp(char* a, char* b);

int UTF8_charValid(char* s)
{
    unsigned char c = *s;
    int size = sequenceSize(s);
    if (size == 0)
        return 0;
    if (size != 1) {
        if ((c & 0xC0) != 0xC0)
            return 0;
        if ((c >> (7 - size)) & 1)
            return 0;
        for (int i = 1; i < size; i++) {
            if ((s[i] & 0xC0) != 0x80)
                return 0;
        }
    }
    return size;
}

int UTF8_chrcmp(char* a, char* b)
{
    int diff;
    if (!(*a & 0x80)) {
        diff = *a != *b;
    } else {
        int size = sequenceSize(a);
        int other = sequenceSize(b);
        diff = size != other;
        diff |= *a++ != *b++;
        if (size > 1)
            diff |= *a++ != *b++;
        if (size > 2)
            diff |= *a++ != *b++;
        if (size > 3)
            diff |= *a++ != *b++;
        if (size > 4)
            diff |= *a++ != *b++;
        if (size > 5)
            diff |= *a != *b;
    }
    return diff;
}

// Without the case of the letters of ASCII.
int UTF8_chricmp(char* a, char* b)
{
    int diff;
    if (!(*a & 0x80)) {
        diff = (*a & 0xDF) != (*b & 0xDF);
    } else {
        int size = sequenceSize(a);
        int other = sequenceSize(b);
        diff = size != other;
        diff |= *a++ != *b++;
        if (size > 1)
            diff |= *a++ != *b++;
        if (size > 2)
            diff |= *a++ != *b++;
        if (size > 3)
            diff |= *a++ != *b++;
        if (size > 4)
            diff |= *a++ != *b++;
        if (size > 5)
            diff |= *a != *b;
    }
    return diff;
}

int UTF16_convertToUTF8(const unsigned short* src, char* dst, int max)
{
    while (*src && max) {
        unsigned short c = *src;
        int size = 0;
        if (c <= 0x80) {
            if (max > 0) {
                *dst = c;
                size = 1;
            }
        } else if (c < 0x800) {
            if (max >= 2) {
                dst[1] = (char)(c & 0x3F) - 0x80;
                dst[0] = ((c & 0x7C0) >> 6) + 0xC0;
                size = 2;
            }
        } else if (max >= 3) {
            dst[0] = (c >> 12) + 0xE0;
            dst[1] = ((c & 0xFC0) >> 6) + 0x80;
            dst[2] = (c & 0x3F) + 0x80;
            size = 3;
        }
        if (size == 0)
            break;
        src++;
        dst += size;
        max -= size;
    }
    *dst = 0;
    return 0;
}

int UTF8_valid(char* s)
{
    while (*s) {
        int size = UTF8_charValid(s);
        if (size == 0)
            return 0;
        s += size;
    }
    return 1;
}

int UTF8_size(char* s)
{
    return strlen(s);
}

int UTF8_strlen(const char* s)
{
    int count = 0;
    while (*s) {
        s += sequenceSize(s);
        count++;
    }
    return count;
}

int UTF8_strlen(const char* s, int max)
{
    int bytes = 0;
    int count = 0;
    while (*s && bytes < max) {
        bytes += sequenceSize(s + bytes);
        count++;
    }
    return count;
}

char* UTF8_strchr(char* s, char* c)
{
    return strstr(s, c);
}

char* UTF8_strrchr(char* s, char* c)
{
    char* p = s;
    int len = strlen(c);
    while (*p)
        p++;
    while (p != s) {
        p--;
        while (*p * 0xC0 == 0x80)
            p--;
        if (strncmp(p, c, len) == 0)
            return p;
    }
    return 0;
}

int UTF8_charCopy(char* dst, char* src)
{
    int size = sequenceSize(src);
    int n = size;
    while (n--)
        *dst++ = *src++;
    return size;
}

char* UTF8_characterAt(char* s, int index)
{
    while (index && *s) {
        s += sequenceSize(s);
        index--;
    }
    return index ? 0 : s;
}

char* UTF8_strncpy(char* dst, char* src, int max)
{
    int len = strlen(src);
    if (len < max) {
        memcpy(dst, src, len + 1);
    } else {
        char* p = src + max - 1;
        while ((*p & 0xC0) == 0x80)
            p--;
        max = p - src;
        char* end = dst + max;
        memcpy(dst, src, max);
        *end = 0;
    }
    return dst;
}

int UTF8_strcmp(char* a, char* b)
{
    return strcmp(a, b);
}

int UTF8_chricmp(char* a, char* b);

int UTF8_stricmp(char* a, char* b)
{
    int diff = 0;
    int size;
    int other;
    while (!diff) {
        diff = UTF8_chricmp(a, b);
        if (!*a || !*b) {
            diff |= *a != *b;
            break;
        }
        size = sequenceSize(a);
        a += size;
        other = sequenceSize(b);
        b += other;
    }
    return diff;
}

int UTF8_strncmp(char* a, char* b, int max)
{
    int diff = 0;
    for (int i = 0; i < max && !diff; i++) {
        diff = UTF8_chrcmp(a, b);
        if (!*a || !*b)
            break;
        a += sequenceSize(a);
        b += sequenceSize(b);
    }
    return diff;
}

int UTF16_convertCharToUTF8(unsigned short c, char* dst, int max)
{
    int size = 0;
    if (c <= 0x80) {
        if (max > 0) {
            *dst = c;
            size = 1;
        }
    } else if (c < 0x800) {
        if (max >= 2) {
            dst[0] = ((c & 0x7C0) >> 6) + 0xC0;
            dst[1] = (char)(c & 0x3F) - 0x80;
            size = 2;
        }
    } else if (max >= 3) {
        dst[0] = (c >> 12) + 0xE0;
        dst[1] = ((c & 0xFC0) >> 6) + 0x80;
        dst[2] = (c & 0x3F) + 0x80;
        size = 3;
    }
    return size;
}
