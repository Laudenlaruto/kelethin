// Text table lookup (main/textRemoveText).
#ifndef TEXT_H
#define TEXT_H

// 8192-slot open-addressing hash table of text records: "key\0" padded to an even size, then UTF-16 text.
extern char *table[];
extern unsigned short unknownBuffer[];  // 16 slots of 20 UTF-16 units ("NF:" + first 16 key chars)
extern char unknownSpinner;

extern "C" {
__SIZE_TYPE__ strlen(const char *s);
int strcmp(const char *a, const char *b);
void *memset(void *p, int c, __SIZE_TYPE__ n);
}

// Jenkins one-at-a-time hash of the key, folded to the table size. The callers inline it; retail also keeps one
// out-of-line copy, one_at_a_time().
inline int hashKey(char *key, int len)
{
    int hash = 0;
    for (int i = 0; i < len; i++) {
        hash += key[i];
        hash += hash << 10;
        hash ^= hash >> 6;
    }
    hash += hash << 3;
    hash ^= hash >> 11;
    return hash & 0x1FFF;
}

int one_at_a_time(char *key, int len);
void textRemoveText(void *buf);
void textAddText(void *buf);
unsigned short *textGetString(char *name);
unsigned short *textGetStringNoNotFound(char *name);

#endif
