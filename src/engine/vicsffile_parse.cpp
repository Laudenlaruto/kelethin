// VICSFFile: Parse.
#include "vicsffile.h"

extern "C" int printf(const char *format, ...);

int VICSFFile::Parse(const char *name, VIESFParse &parse, VIScene &scene)
{
    VIFile file;
    printf("Decompressing %s\n", name);
    if (file.Open(name, 33) < 0)
        return -1;
    if (Parse(file, parse, scene) < 0)
        return -1;
    return 0;
}

int VICSFFile::Parse(void *data, long size, VIESFParse &parse, VIScene &scene)
{
    VIFile file;
    printf("Decompressing memory file (%d bytes)\n", size);
    if (file.Open(data, size, 33, size) < 0)
        return -1;
    if (Parse(file, parse, scene) < 0)
        return -1;
    return 0;
}
