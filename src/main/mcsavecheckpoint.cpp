// MC_SaveCheckPoint (unit main/convertPointersToIndicies), on its own: saves the game to the RAM slot at a check point when a
// player is alive, and records where each player stands as the spawn point.
#include "net.h"

#include "saveslot.h"
extern int actLevelCount[];
extern ActLevel *allActs[];
extern int actCount;
extern int curAct;
extern int MC_CheckPointAge;
extern int playersAlive[4];
extern Point3 MC_SpawnPoint[];
extern "C" int strcmp(const char *, const char *);
extern "C" int strncmp(const char *, const char *, __SIZE_TYPE__);
extern "C" __SIZE_TYPE__ strlen(const char *);
void gameGetFullLevelName(char *buf);
int MC_HasThisLevelBeenSaved(void);
unsigned short *getLongLevelName(char *name);
unsigned short *textGetString(char *name);
void updateRamSlot(int a, int b);

// The act whose level list holds the level name, or -1.
static inline int nameToAct(char *name)
{
    int i, j;
    for (i = 0; i < actCount; i++) {
        for (j = 0; j < actLevelCount[i]; j++) {
            if (strncmp(allActs[i][j].name, name, strlen(allActs[i][j].name)) == 0)
                goto done;
        }
    }
done:
    return i != actCount ? i : -1;
}

// Saves the game to the RAM slot (announcing the check point when b is set) and remembers where the players stand.
void MC_SaveCheckPoint(int a, int b, int c)
{
    char buf[0x100];
    int i, alive = 0;
    for (int k = 0; k < nmPlayers; k++) {
        Creature *cr = player[k].creature;
        if (cr && !(cr->flags & 8) && player[k].hp > 0.0f)
            alive = 1;
    }
    if (!alive)
        return;
    if (curAct != -1) {
        gameGetFullLevelName(buf);
        if (nameToAct(buf) == -1) {
            hudSetInfoMessage(textGetString("CheckPoint"), 0xB4, -1, 0);
            return;
        }
        // The first level of an act is saved quietly the first time.
        if ((strcmp(allActs[curAct][0].name, buf) != 0 || MC_HasThisLevelBeenSaved()) && strcmp(buf, "nas") != 0) {
            if (b)
                hudSetInfoMessage(getLongLevelName(buf), 0xB4, -1, 0);
            else
                hudSetInfoMessage(textGetString("CheckPoint"), 0xB4, -1, 0);
        }
    }
    updateRamSlot(a, 0);
    MC_CheckPointAge = 0;
    for (i = 0; i < nmPlayers; i++) {
        Creature *cr = player[i].creature;
        if (cr)
            MC_SpawnPoint[i] = cr->pos;
        else
            MC_SpawnPoint[playersAlive[0]] = player[playersAlive[0]].creature->pos;
    }
}
