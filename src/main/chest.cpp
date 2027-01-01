// Unit main/Container (Chest).
#include "gameobject.h"
#include "trigger.h"
#include "timer.h"
#include "container.h"
#include "player.h"
#include "vec.h"
#include "map.h"

extern GameObject::resourceMap *chestResourceList[];
extern char levelName[];

// Loads the chest's contents (parts), amount (gold), two flag bytes and whether it is open; an open one plays its opening
// animation to the end (and drops the ready flag when empty). look picks the resources of its look.
int Chest::msg_load(char *buf)
{
    char *start = buf;
    int v = *(int *)((buf += 4) - 4);
    short s = *(short *)((buf += 2) - 2);
    buf++;
    parts = v;
    gold = s;
    char c = buf[-1];
    buf++;
    bomb = c;
    char d = buf[-1];
    buf += 4;
    look = d;
    int open = *(int *)(buf - 4);
    opened = open;
    if (open) {
        animAdd(&anim, (AnimationHeader *)resources[3].anim, 0x204);
        animSetToEnd(&anim);
        if (gold <= 0)
            flags &= 0xFFEFFFFF;
    }
    setResource(chestResourceList[look]);
    return buf - start;
}

extern char layoutPadding1234567890abcdef[];

Chest::Chest(Point3 pos, short h, char **tags, int type) : GameObject(pos, chestResourceList[type], tags)
{
    float mult = 1.0f;
    heading = h;
    look = type;
    bomb = eRand() < 2000;
    if (!strcmp(levelName + 0x51, "cellar1") || !strcmp(levelName + 0x51, "tutor"))
        bomb = 0;
    char *key = "gold";
    if (findTagString(key, 0))
        mult = findTagFloat(key, 0);
    if (findTagInt("bomb", 0))
        bomb = 1;
    if (levelFlags & 0x10000)
        mult += mult;
    if (levelFlags & 0x8000)
        mult *= 3.0f;
    gold = (int)((int)(eRand() % 12 + 12) * mult * gameTreasureRamp());
    if (!strcmp(levelName + 0x51, "tutor"))
        gold = 0;
    flags |= 0x100018;
    height = 25.0f;
    radius = 22.0f;
    int mode = 0;
    if (gold) {
        mode = 1;
        if (gold >= 40)
            mode = gold < 80 ? 2 : 4;
    }
    if (*(signed char *)&bomb) {
        gold = 0;
        mode = 8;
    }
    parts = modelGetActiveChunks((_modelHeader *)resources[1].anim, mode);
    animInitState(&anim);
}
