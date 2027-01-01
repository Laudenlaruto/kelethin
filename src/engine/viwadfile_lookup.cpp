// VIWadFile: the directory of the archive, by the names' hash.
#include "viwadfile.h"

extern "C" char *strcpy(char *to, const char *from);

VIWadEntry *VIWadFile::LookupEntry(const char *name)
{
    int hash = HashStringLowercase(name);
    VIWadEntry *result = 0;
    for (int i = 0; i < count; i++) {
        if (entries[i].hash == hash) {
            result = &entries[i];
            break;
        }
    }
    return result;
}

int VIWadFile::HashStringLowercase(const char *name)
{
    char text[256];
    char *p = text;
    strcpy(p, name);
    int hash = 0;
    while (*p) {
        if (*p >= 'A' && *p <= 'Z')
            *p += 'a' - 'A';
        hash = hash * 131 + *p;
        p++;
    }
    return hash;
}
