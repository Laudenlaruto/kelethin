#include "net.h"
#include "savegame.h"

extern char ramSlot[];
extern Camera *gameCam;
int jumpGateSaveFootPrint(void);
extern "C" __SIZE_TYPE__ strlen(const char *s);

short getPackChecksum(void)
{
    short sum = 0;
    char *p = ramSlot + 0x70;
    int n = gameCam->GetSaveFootPrint();
    n += jumpGateSaveFootPrint();
    n += 0x1008;
    n += 0x5DBE;
    for (int i = 0; i < n; i++)
        sum += (signed char)p[i] - i;
    for (int i = 0; i < 3; i++) {
        n += 0xE;
        n += 0x5DB0;
    }
    p += n;
    while ((p - ramSlot) & 3)
        p++;
    char *q = p;
    n = 0x24;
    while (*q) {
        q += 0x24;
        n += 0x24;
    }
    for (int i = 0; i < n; i++)
        sum += (signed char)p[i] - i;
    n = 0;
    SaveTail *t = (SaveTail *)&ramSlot[0x1B610];
    for (int i = 0; i < 26 && t->rec[i].name[0]; i++) {
        for (int j = 0; j < (int)strlen(t->rec[i].name); j++)
            sum += j * t->rec[i].name[j];
        sum -= t->rec[i].size;
        n += t->rec[i].size;
    }
    for (int i = 0; i < n; i++)
        sum += ramSlot[0x1B898 + i] * i;
    return sum;
}
