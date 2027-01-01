// amx_SetString (main/amx_BrowseRelocate), on its own.
extern int amx_LittleEndian;
extern "C" __SIZE_TYPE__ strlen(const char *);
extern "C" void *memcpy(void *, const void *, __SIZE_TYPE__);

inline void swapBytes(int *v)
{
    unsigned char *s = (unsigned char *)v;
    unsigned char t;
    t = s[0];
    s[0] = s[3];
    s[3] = t;
    t = s[1];
    s[1] = s[2];
    s[2] = t;
}

// Puts a text into the memory of a script: `pack`ed, four letters to a cell with the first one on top, or one letter to a cell.
extern "C" int amx_SetString(int *dest, char *source, int pack)
{
    int i;
    int len = strlen(source);
    if (pack) {
        dest[(unsigned)len / 4] = 0;
        memcpy(dest, source, len);
        if (amx_LittleEndian) {
            len /= 4;
            while (len >= 0)
                swapBytes(&dest[len--]);
        }
    } else {
        for (i = 0; i < len; i++)
            dest[i] = source[i];
        dest[len] = 0;
    }
    return 0;
}
