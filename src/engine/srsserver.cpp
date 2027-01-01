// The address of the realm server, when a file on the disc names another one.
#include "vifile.h"

extern "C" {
int printf(const char *format, ...);
void *memset(void *to, int value, __SIZE_TYPE__ size);
char *strchr(const char *text, int letter);
}

char *LoadSRSServer()
{
    static char filebuf[512];
    VIFile file;
    if (file.Open("data/ui/srs.txt", 33) == 0) {
        file.Seek(0, VIFile::SEEK_FROM_END);
        int size = file.Tell();
        if (size <= 0)
            return 0;
        memset(filebuf, 0, sizeof(filebuf));
        file.Seek(0, VIFile::SEEK_BEGIN);
        file.Read(filebuf, sizeof(filebuf));
        file.Close();
        char *end = strchr(filebuf, '\n');
        if (end)
            *end = 0;
        end = strchr(filebuf, '\r');
        if (end)
            *end = 0;
        printf("Loaded SRS server = %s\n", filebuf);
        return filebuf;
    }
    return 0;
}
