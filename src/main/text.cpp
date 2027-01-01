// Text table lookup (main/textRemoveText).
#include "../ptrint.h"
#include "text.h"

// Looks a key up; a missing key gets a "NF:<key>" placeholder from a ring of 16 buffers.
unsigned short *textGetString(char *name)
{
    char key[0x200];
    char *d = key;
    while (*name) {
        if (*name != '"')
            *d++ = *name;
        name++;
    }
    *d = 0;
    int len = strlen(key);
    int idx = hashKey(key, len);
    char **slot;
    for (;;) {
        slot = &table[idx];
        if (*slot == 0) {
            unknownSpinner = (unknownSpinner + 1) & 0xF;
            memset(&unknownBuffer[unknownSpinner * 20], 0, 40);
            unsigned short *o = &unknownBuffer[unknownSpinner * 20];
            o[0] = 'N';
            o[1] = 'F';
            o[2] = ':';
            for (int i = 0; i < 16; i++)
                o[3 + i] = key[i];
            return o;
        }
        if (strcmp(key, *slot) == 0)
            break;
        idx = (idx + 1) & 0x1FFF;
    }
    return (unsigned short *)(((ptrint)*slot + len + 2) & ~1);
}

// Puts every record of a text block into the table: the key, then the text at the next even address.
void textAddText(void *buf)
{
    char *rec = (char *)buf;
    while (*rec) {
        int len = strlen(rec);
        short idx = hashKey(rec, len);
        while (table[idx])
            idx = (idx + 1) & 0x1FFF;
        table[idx] = rec;
        rec = (char *)(((ptrint)rec + len + 2) & ~1);
        short *t = (short *)rec;
        while (*t)
            t++;
        rec = (char *)(t + 1);
    }
}

// Takes every key of a text block out of the table.
void textRemoveText(void *buf)
{
    char *rec = (char *)buf;
    while (*rec) {
        int len = strlen(rec);
        short idx = hashKey(rec, len);
        while (rec != table[idx])
            idx = (idx + 1) & 0x1FFF;
        rec = (char *)(((ptrint)rec + len + 2) & ~1);
        table[idx] = 0;
        short *t = (short *)rec;
        while (*t)
            t++;
        rec = (char *)(t + 1);
    }
}

// Like textGetString, but a missing key gives 0. The probe keeps the slot address in a variable (`slot`).
unsigned short *textGetStringNoNotFound(char *name)
{
    char key[0x200];
    char *d = key;
    while (*name) {
        if (*name != '"')
            *d++ = *name;
        name++;
    }
    *d = 0;
    int len = strlen(key);
    int idx = hashKey(key, len);
    char **slot;
    for (;;) {
        slot = &table[idx];
        if (*slot == 0)
            return 0;
        if (strcmp(key, *slot) == 0)
            break;
        idx = (idx + 1) & 0x1FFF;
    }
    return (unsigned short *)(((ptrint)*slot + len + 2) & ~1);
}

int one_at_a_time(char *key, int len)
{
    return hashKey(key, len);
}
