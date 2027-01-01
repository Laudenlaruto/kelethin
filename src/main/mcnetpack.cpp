#include "net.h"
#include "savegame.h"

inline void MC_ByteCopy(void *d, void *s, int n)
{
    for (int i = 0; i < n; i++)
        ((char *)d)[i] = ((char *)s)[i];
}

extern char ramSlot[];
extern char D_00839AD8[];
extern Camera *gameCam;
int jumpGateSaveFootPrint(void);
short getPackChecksum(void);
extern "C" void *memcpy(void *dst, const void *src, __SIZE_TYPE__ n);

int MC_NetPack(void)
{
    char *base = ramSlot;
    *(short *)(base + 0x6E) = getPackChecksum();
    char *dst = base + 0x70;
    dst = gameCam->GetSaveFootPrint() + dst;
    dst += jumpGateSaveFootPrint();
    dst += 0x1008;
    dst += 0x5DBE;
    char *src = dst;
    for (int i = 0; i < 3; i++) {
        src += 0xE;
        src += 0x5DB0;
    }
    while ((src - ramSlot) & 3)
        src++;
    while ((dst - ramSlot) & 3)
        dst++;
    GameState *s = (GameState *)src;
    for (;;) {
        MC_ByteCopy(dst, s, sizeof(GameState));
        dst += sizeof(GameState);
        if (!s->name[0])
            break;
        s++;
    }
    while ((dst - ramSlot) & 3)
        dst++;
    SaveTail *t = (SaveTail *)&ramSlot[0x1B610];
    int total = 0;
    int n;
    for (n = 0; n < 26 && t->rec[n].name[0]; n++)
        ;
    *(int *)dst = n;
    dst += 4;
    for (int i = 0; t->rec[i].name[0]; i++) {
        *(SavedLevel *)dst = t->rec[i];
        dst += sizeof(SavedLevel);
        total += t->rec[i].size;
    }
    while ((dst - ramSlot) & 3)
        dst++;
    memcpy(dst, D_00839AD8, total);
    dst += total;
    return dst - ramSlot;
}
