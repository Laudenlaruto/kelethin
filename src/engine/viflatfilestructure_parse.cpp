// VIFlatFileStructure: the files in one block of data; each is the length of the name, the name, the length and the text.
#include "viflatfile.h"

extern "C" {
void *memset(void *to, int value, __SIZE_TYPE__ size);
void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);
void *__wrap_malloc(unsigned int size);
void __wrap_free(void *p);
unsigned int sceLibnetHtonl(unsigned int value);
}

void VIFlatFileStructure::ParseFileStructureData(const char *data, int size)
{
    if (!data || size <= 0)
        return;
    int at = 0;
    while (at < size) {
        int length = 0;
        char name[1024];
        memcpy(&length, data + at, sizeof(length));
        at += sizeof(length);
        length = sceLibnetHtonl(length);
        if (at > size)
            return;
        memset(name, 0, sizeof(name));
        memcpy(name, data + at, length);
        at += length;
        if (at > size)
            return;
        int count = 0;
        memcpy(&count, data + at, sizeof(count));
        at += sizeof(count);
        count = sceLibnetHtonl(count);
        if (at > size)
            return;
        char *text = (char *)__wrap_malloc(count);
        if (!text)
            return;
        memset(text, 0, count);
        memcpy(text, data + at, count);
        at += count;
        if (at > size) {
            __wrap_free(text);
            return;
        }
        root.MakeFile(name, text, count);
        __wrap_free(text);
    }
}
