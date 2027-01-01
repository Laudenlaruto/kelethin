// Searching and copying strings.

extern "C" {
__SIZE_TYPE__ strlen(const char *s);
char *strstr(const char *s, const char *wanted);
}
int strIndexOf(const char *s, char c, unsigned int from, unsigned int size);

// The nth place where c is.
int nthIndexOf(const char *s, char c, unsigned int nth, unsigned int size)
{
    if (!size)
        return -1;
    int index = -1;
    unsigned int i = 0;
    do {
        index = strIndexOf(s, c, index + 1, size);
        i++;
    } while (index >= 0 && i < nth);
    return index;
}

int strIndexOf(const char *s, const char *wanted, unsigned int from)
{
    if (from >= strlen(s))
        return -1;
    const char *found = strstr(s + from, wanted);
    if (!found)
        return -1;
    return found - s;
}

unsigned short *strncpyWide(unsigned short *to, const unsigned short *from, unsigned int size)
{
    unsigned int i;
    size--;
    for (i = 0; i < size; i++) {
        to[i] = from[i];
        if (!from[i])
            break;
    }
    if (i == size)
        to[size] = 0;
    return to;
}
