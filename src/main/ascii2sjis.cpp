// Unit main/Ascii2Sjis.
#include "ascii2sjis.h"

extern "C" __SIZE_TYPE__ strlen(const char *s);

// Converts an ASCII character to its double-byte (full-width) Shift-JIS code: punctuation through a lookup table (`first` is what is left
// out of it before the character's group, plus one), digits and letters by offset from the first code of their range.
unsigned int Ascii2Sjis(unsigned char c)
{
    unsigned short code = 0;
    int first = 0;
    int range = 0;
    if (c >= 0x20 && c <= 0x2F)
        first = 1;
    else if (c >= 0x30 && c <= 0x39)
        range = 0;
    else if (c >= 0x3A && c <= 0x40)
        first = 0xB;
    else if (c >= 0x41 && c <= 0x5A)
        range = 1;
    else if (c >= 0x5B && c <= 0x60)
        first = 0x25;
    else if (c >= 0x61 && c <= 0x7A)
        range = 2;
    else if (c >= 0x7B && c <= 0x7E)
        first = 0x3F;
    else
        return 0;
    if (first)
        code = ascii_special[c - first - 31][0];
    else
        code = ascii_table.code[range][0] + c - ascii_table.code[range][1];
    return code;
}

// Converts an ASCII string to Shift-JIS, storing each code with its two bytes swapped, and ends dst with 0.
void AsciiString2Sjis(unsigned char *src, unsigned short *dst)
{
    int i = 0;
    int n = strlen((char *)src);
    if (n > 0) {
        unsigned short *out = dst;
        do {
            unsigned int v = Ascii2Sjis(src[i]);
            unsigned int hi = v >> 8;
            v &= 0xFF;
            hi &= 0xFF;
            v <<= 8;
            i++;
            *out = hi | v;
            out++;
        } while (i < n);
    }
    dst[i] = 0;
}
