// VIFlatFile: Initialize.
#include "viflatfile.h"

extern "C" {
void *malloc(__SIZE_TYPE__ size);
void free(void *p);
void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);
char *__wrap_strdup(const char *s);
int printf(const char *format, ...);
}

void VIFlatFile::Initialize(const char *newName, const char *newData, int newSize)
{
    if (newName && newData && newSize > 0) {
        if (name)
            free(name);
        name = __wrap_strdup(newName);
        if (data)
            free(data);
        data = (char *)malloc(newSize);
        memcpy(data, newData, newSize);
        size = newSize;
        printf("Adding flat file %s\n", newName);
    }
}
