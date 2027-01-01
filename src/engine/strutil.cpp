// srs/strutil: small string functions.

extern "C" int sprintf(char *to, const char *format, ...);

int strIndexOf(const char *text, char wanted, unsigned int from, unsigned int length)
{
    for (unsigned int i = from; i < length; i++) {
        if (text[i] == wanted)
            return i;
    }
    return -1;
}

int strIndexOf(const char *text, char wanted, unsigned int length)
{
    for (unsigned int i = 0; i < length; i++) {
        if (text[i] == wanted)
            return i;
    }
    return -1;
}

const char *strchr(const char *text, int wanted, unsigned int length)
{
    for (unsigned int i = 0; i < length; i++) {
        if (text[i] == wanted)
            return text + i;
        if (!text[i])
            return 0;
    }
    return 0;
}

char *padZero(char *to, int number, int width)
{
    sprintf(to, "%0*d", width, number);
    return to;
}

int strcount(const char *text, char wanted, unsigned int length)
{
    int count = 0;
    for (unsigned int i = 0; i < length; i++) {
        if (text[i] == wanted)
            count++;
    }
    return count;
}

int strlenWide(const unsigned short *text)
{
    int length = 0;
    while (*text) {
        text++;
        length++;
    }
    return length;
}

char *UpStr(char *text)
{
    if (!text)
        return 0;
    for (int i = 0; text[i]; i++) {
        if (text[i] >= 'a' && text[i] <= 'z')
            text[i] -= 32;
    }
    return text;
}
