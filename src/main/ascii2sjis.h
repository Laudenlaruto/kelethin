// Unit main/Ascii2Sjis.
#ifndef ASCII2SJIS_H
#define ASCII2SJIS_H

// The first Shift-JIS code of a range and the ASCII character it stands for.
struct SjisRanges {
    unsigned short code[3][2];
};

extern unsigned short ascii_special[33][2]; // the punctuation: Shift-JIS code, ASCII character
extern SjisRanges ascii_table;              // digits, upper case, lower case

unsigned int Ascii2Sjis(unsigned char c);
void AsciiString2Sjis(unsigned char *src, unsigned short *dst);

#endif
