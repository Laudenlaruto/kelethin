// The warp menu (warp.h), on the game's side
#include "../../src/main/gameobject.h"
#include "../../src/main/net.h"
#include "../../src/main/saveslot.h"
#include "character.h"
#include "warp.h"

extern "C" int snprintf(char *, __SIZE_TYPE__, const char *, ...);
extern ActLevel *allActs[];
extern int actLevelCount[], actCount, curAct, jumping, nmPlayersAlive;
extern char levelName[], recallOn;
const char *levelEntrance(const char *level);      // (main.cpp)
void newLevel(char *name);
void gameGetFullLevelName(char *to);
unsigned short *getLongLevelName(char *path);
int gameCheckNoSaveZone();
int engineTaskActive(char *name);
int MC_Busy();
void engineAddTask(void (*task)(), int priority, char *name, int flags);
void engineRemoveTask(void (*task)());

namespace {
const int MOST = 20, PARTS = 16;
struct Place { char *parts[PARTS]; int count, part; };      // the parts of a dungeon share a line
Place places[5][MOST];
int placeCount[5];
char *target = 0;

void nameOf(const char *level, char *to, int room) { gameText(to, room, getLongLevelName((char *)level)); }
int worldLength(const char *level) { const char *end = strchr(level, '_'); return end ? end - level : strlen(level); }
void findPlaces()
{
    for (int a = 0; a < actCount && a < 5 && !placeCount[a]; a++)
        for (int i = 0; i < actLevelCount[a]; i++) {
            char *l = allActs[a][i].name;
            const int n = worldLength(l);
            Place *last = placeCount[a] ? &places[a][placeCount[a] - 1] : 0;
            if (!strcmp(l, "gameComplete"))
                continue;
            char name[64], before[64] = "";
            nameOf(l, name, sizeof name);
            if (last)
                nameOf(last->parts[0], before, sizeof before);
            const bool same = last && worldLength(last->parts[0]) == n && !strncmp(last->parts[0], l, n);
            if (same || (last && !strcmp(name, before))) {
                if (same && !strchr(last->parts[0], '_'))       // the name alone is no place of its own when it has parts
                    last->parts[0] = l;
                else if (last->count < PARTS)
                    last->parts[last->count++] = l;
            } else if (placeCount[a] < MOST)
                places[a][placeCount[a]].parts[0] = l, places[a][placeCount[a]++].count = 1;
        }
}
bool isHere(const char *level)
{
    char full[0x100];
    gameGetFullLevelName(full);
    const int n = strlen(level);
    return !strncmp(full, level, n) && (!full[n] || (full[n] == '_' && !strchr(level, '_')));
}
void step()
{
    engineRemoveTask(step);
    char *to = target;
    target = 0;
    if (!to || !gameIsFree() || !nmPlayersAlive || levelName[0])
        return;
    if (recallOn || jumping || MC_Busy() || engineTaskActive((char *)"jumpgate") || engineTaskActive((char *)"deathTask") || gameCheckNoSaveZone())     // as for a gate scroll
        hudSetInfoMessage(textGetString((char *)"ErrorCannotRecall"), 180, -1, 0);
    else
        newLevel((char *)levelEntrance(to));
}
}

int warpRows(int act, CharacterRow *rows, int most)
{
    if (!gameIsFree() || !nmPlayersAlive)
        return 0;
    findPlaces();
    if (act >= actCount || act >= 5)
        return 0;
    memset(rows, 0, sizeof *rows * most);
    int n = 0;
    for (; n < placeCount[act] && n < most; n++) {
        const Place &p = places[act][n];
        nameOf(p.parts[p.part], rows[n].name, sizeof rows[n].name);
        if (p.count > 1)
            snprintf(rows[n].value, sizeof rows[n].value, "Part %d of %d", p.part + 1, p.count);
        strcpy(rows[n].about, isHere(p.parts[p.part]) ? "You are here."
                              : act == curAct ? "All players go there. What you did in this act stays as it is."
                                              : "This is another act. The game then forgets your quest log, and what you did in the places of the act you leave. To keep a way back, save first, and use another save afterwards.");
    }
    return n;
}

bool warpChange(int act, int row, int by)
{
    if (act >= 5 || row >= placeCount[act])
        return false;
    Place &p = places[act][row];
    if (by || isHere(p.parts[p.part]))
        return p.part = (p.part + by + p.count) % p.count, false;
    target = p.parts[p.part];
    engineAddTask(step, 0x32, (char *)"warp", 1);
    return true;
}
