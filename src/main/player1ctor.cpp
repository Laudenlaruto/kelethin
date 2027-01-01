// Player1's constructor (main/Prop), on its own.
#include "gameobject.h"

extern char gotPlayerStartThisLevel;    // how well the start that was taken fits: 1 any, 2 where the players come from, 3 the one they asked for
extern char recallEnter;
extern char levelName[];
extern char startEntranceName[];
extern Point3 playerStartPos[4];
extern short playerStartYaw[4];
extern "C" int strcmp(const char *, const char *);
Point3 objectFindEmptySpot(Point3 near, int radius, int room, char *found);

// A place where the players can start. The first one of a level counts, until one fits better: that for those who come from the last level, the gate for
// those who were called back, or the one whose name was asked for. The four players then stand round it.
Player1::Player1(Point3 at, short h, char **tags) : GameObject(at, 0, tags)
{
    int taken = 0;
    heading = h;
    flags |= 3;
    if (gotPlayerStartThisLevel == 3)
        return;
    char *from = findTagString("from", 0);
    char *name = findTagString("name", 0);
    if (gotPlayerStartThisLevel <= 0 || (gotPlayerStartThisLevel < 2 && findTagInt("default", 0))) {
        taken = 1;
        gotPlayerStartThisLevel = 1;
    }
    if (from && strcmp(levelName + 0xF2, from) == 0 && !recallEnter) {
        taken = 1;
        gotPlayerStartThisLevel = 2;
    }
    if (recallEnter && from && strcmp(from, "gate") == 0) {
        taken = 1;
        gotPlayerStartThisLevel = 3;
    }
    if (name && !recallEnter && strcmp(startEntranceName, name) == 0) {
        taken = 1;
        gotPlayerStartThisLevel = 3;
    }
    if (taken) {
        for (int i = 0; i < 4; i++) {
            playerStartPos[i] = objectFindEmptySpot(pos, 36, 24, 0);
            playerStartYaw[i] = heading + (int)((unsigned)syncRand() % 4000) - 2000;
        }
    }
}
