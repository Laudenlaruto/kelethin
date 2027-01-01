// VIIconDefinition: the title of a file on the memory card, in the characters of the console.
#include "viicondefinition.h"

extern "C" {
__SIZE_TYPE__ strlen(const char *s);
char *strcpy(char *to, const char *from);
}

// the code, and the character it stands for
extern unsigned short sAsciiSpecial[33][2];
extern unsigned short sAsciiTable[3][2];    // digits, capital and small letters

int VIIconDefinition::SetTitle(const char *text)
{
    char line[48];
    int length = strlen(text);
    int breaks = 0;
    int at = -1;
    int i;
    for (i = 0; i < length; i++) {
        if (text[i] == '\n') {
            breaks++;
            at = i;
            if (breaks >= 2)
                return -1;
        }
    }
    if (at >= 17)
        return -1;
    strcpy(line, text);
    if (breaks) {
        if (length >= 34)
            return -1;
        for (i = at; i < length; i++)
            line[i] = line[i + 1];
        line[length - 1] = 0;
    } else {
        if (length >= 33)
            return -1;
    }
    AsciiString2Sjis(line, title);
    if (breaks)
        secondLine = at * 2;
    else
        secondLine = 32;
    return 0;
}

unsigned short VIIconDefinition::Ascii2Sjis(char c)
{
    int special = 0;
    int set;
    if (c >= 32 && c < 48)
        special = 1;
    else if (c >= 48 && c < 58)
        set = 0;
    else if (c >= 58 && c < 65)
        special = 11;
    else if (c >= 65 && c < 91)
        set = 1;
    else if (c >= 91 && c < 97)
        special = 37;
    else if (c >= 97 && c < 123)
        set = 2;
    else if (c >= 123 && c < 127)
        special = 63;
    else
        return 0;
    unsigned short code;
    if (special)
        code = sAsciiSpecial[c - special - 31][0];
    else
        code = sAsciiTable[set][0] + c - sAsciiTable[set][1];
    return code;
}

void VIIconDefinition::AsciiString2Sjis(char *text, unsigned short *to)
{
    int length = strlen(text);
    int i;
    for (i = 0; i < length; i++) {
        unsigned short code = Ascii2Sjis(text[i]);
        to[i] = (code >> 8) | ((code & 0xFF) << 8);
    }
    to[i] = 0;
}
