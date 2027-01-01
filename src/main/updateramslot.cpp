// updateRamSlot (unit main/convertPointersToIndicies): snapshots the running game into the RAM slot: the info header, the camera, the
// jump gates, the level seeds, every player and the script game state, then the level entities.
#include "net.h"

#include "saveslot.h"

extern char ramSlot[];
extern SavedSeeds levelSeeds;
extern PlayerBytes tempPlayerStruct[];
extern int actCount;
extern int actLevelCount[];
extern ActLevel *allActs[];
extern char levelName[];
extern Camera *gameCam;
extern int gameAutoMapMode;
extern int curPlaySeconds;
extern unsigned char gameOver;
extern int validLocalPlayer;
extern "C" int strncmp(const char *, const char *, __SIZE_TYPE__);
extern "C" void *memcpy(void *, const void *, __SIZE_TYPE__);
extern "C" char *strcpy(char *, const char *);
extern "C" __SIZE_TYPE__ strlen(const char *);
int jumpGateSave(char *p);
void convertPointersToIndicies(int p);
int netPlayerIsLocal(int i);
void gameGetFullLevelName(char *buf);
char *scriptGameStateEntry(int i, int *v);
void MC_SaveLevelEntities(char *name);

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

void updateRamSlot(int a, int b)
{
    char name[0x100];
    int value;
    int i;
    if (gameOver)
        strcpy(name, "gameComplete");
    else
        gameGetFullLevelName(name);
    if (nameToAct(name) == -1)
        return;
    char *base = ramSlot;
    char *p = base;
    InfoHeader *h = (InfoHeader *)p;
    if (gameOver)
        strcpy(h->name, "gameComplete");
    else
        strcpy(h->name, levelName + 0x51);
    strcpy(h->sub, levelName + 0xA1);
    h->playSeconds = curPlaySeconds;
    h->players = b ? 1 : nmPlayers;
    h->f6D = a;
    h->difficulty = gameDifficulty;
    h->playerBytes = sizeof(PlayerBytes);
    p += sizeof(InfoHeader);
    p += gameCam->Save(p);
    p += jumpGateSave(p);
    *(SavedSeeds *)p = levelSeeds;
    p += sizeof(SavedSeeds);
    memcpy(p, &gameAutoMapMode, 4);
    p += 4;
    if (b) {
        int count = 1;
        memcpy(p, &count, 4);
        p += 4;
        for (i = 0; i < nmPlayers; i++)
            if (netPlayerIsLocal(i))
                break;
        convertPointersToIndicies(i);
        *(Yaw2 *)p = *(Yaw2 *)&player[i].creature->heading;
        p += 2;
        *(PackedPoint3 *)p = *(PackedPoint3 *)&player[i].creature->pos;
        p += 12;
        *(PlayerBytes *)p = tempPlayerStruct[i];
        p += sizeof(PlayerBytes);
        for (i = 1; i < 4; i++) {
            p += 2;
            p += 12;
            p += sizeof(PlayerBytes);
        }
    } else {
        memcpy(p, &nmPlayers, 4);
        p += 4;
        for (i = 0; i < 4; i++) {
            if (i < nmPlayers) {
                convertPointersToIndicies(i);
                if (player[i].creature) {
                    *(Yaw2 *)p = *(Yaw2 *)&player[i].creature->heading;
                    p += 2;
                    *(PackedPoint3 *)p = *(PackedPoint3 *)&player[i].creature->pos;
                    p += 12;
                } else {
                    // A dead player is saved where somebody still stands.
                    int who = validLocalPlayer;
                    if (who < 0 || !player[who].creature) {
                        for (int k = 0; k < nmPlayers; k++) {
                            if (player[k].creature) {
                                who = k;
                                break;
                            }
                        }
                    }
                    *(Yaw2 *)p = *(Yaw2 *)&player[who].creature->heading;
                    p += 2;
                    *(PackedPoint3 *)p = *(PackedPoint3 *)&player[who].creature->pos;
                    p += 12;
                }
                *(PlayerBytes *)p = tempPlayerStruct[i];
                p += sizeof(PlayerBytes);
            } else {
                p += 2;
                p += 12;
                p += sizeof(PlayerBytes);
            }
        }
    }
    while ((p - base) & 3)
        p++;
    i = 0;
    char *entry;
    do {
        entry = scriptGameStateEntry(i++, &value);
        if (entry) {
            strcpy(p, entry);
            *(int *)(p + 0x20) = value;
            p += 0x24;
        }
    } while (entry);
    MC_SaveLevelEntities(name);
}
