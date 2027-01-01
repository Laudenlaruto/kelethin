// Savepoint::msg_getPokeName (unit main/Container), on its own.
#include "net.h"
#include "player.h"
#include "gameobject.h"
extern int nmPlayersAlive;
extern int MC_CheckPointAge;
int MC_Busy(void);
int gameCheckNoSaveZone(void);
void hudSetInfoMessage(unsigned short *text, int frames, int slot, char flag);
void ustrcpy(unsigned short *dst, unsigned short *src);

int Savepoint::msg_getPokeName(unsigned short *out, int who)
{
    int i;
    if (MC_Busy())
        return 0;
    if (gameCheckNoSaveZone()) {
        for (i = 0; i < nmPlayers; i++) {
            if (player[i].creature && ((Player *)player[i].creature)->vehicle)
                break;
        }
        if (i == nmPlayersAlive)
            hudSetInfoMessage(textGetString("SaveInactive"), 180, -1, 0);
        else
            hudSetInfoMessage(textGetString("SaveVehicle"), 180, -1, 0);
        return 0;
    }
    if (netNetworkMode) {
        if (MC_CheckPointAge >= 0x709 && nmReady == -1) {
            ustrcpy(out, textGetString("SaveGameNetPlayersBusy"));
        } else {
            unsigned short *t = textGetString("SaveGameNet");
            ustrcpy(out, t);
        }
        return 1;
    }
    ustrcpy(out, textGetString("SaveGame"));
    return 1;
}
