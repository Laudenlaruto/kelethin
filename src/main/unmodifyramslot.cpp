// unModifyRamSlotForNetSave (unit main/convertPointersToIndicies), on its own: puts the network game's player 0 slot, player

#include "net.h"
#include "saveslot.h"

extern Camera *gameCam;
extern char ramSlot[];
extern char tempPlayerStruct[];
extern Point3 originalPos[];

extern short originalYaw[4];
extern int nmPlayers;
int jumpGateSaveFootPrint(void);

inline void MC_ByteCopy(void *d, void *s, int n)
{
    for (int i = 0; i < n; i++)
        ((char *)d)[i] = ((char *)s)[i];
}

inline char *MC_GetRamPlayerPtr(const int i)
{
    char *p = ramSlot + 0x70;
    p = gameCam->GetSaveFootPrint() + p;
    p += jumpGateSaveFootPrint();
    p += 0x1008;
    for (int k = 0; k < 4; k++) {
        p += 0xE;
        if (k == i)
            return p;
        p += 0x5DB0;
    }
    return 0;
}

inline void MC_SetRamNmPlayers(int n)
{
    char *p = ramSlot;
    *(unsigned short *)(p + 0x6A) = n;
    p += 0x70;
    p = gameCam->GetSaveFootPrint() + p;
    p += jumpGateSaveFootPrint();
    p += 0x1004;
    MC_ByteCopy(p, &n, 4);
    p += 4;
}

void unModifyRamSlotForNetSave(void)
{
    MC_ByteCopy(MC_GetRamPlayerPtr(0), tempPlayerStruct, 0x5DB0);
    MC_SetRamNmPlayers(nmPlayers);

    char *p = ramSlot + 0x70;
    p = gameCam->GetSaveFootPrint() + p;
    p += jumpGateSaveFootPrint();
    p += 0x1008;
    for (int i = 0; i < 4; i++) {
        *(Yaw2 *)p = *(Yaw2 *)&originalYaw[i];
        p += 2;
        *(PackedPoint3 *)p = *(PackedPoint3 *)&originalPos[i];
        p += 12;
        p += 0x5DB0;
    }
}
