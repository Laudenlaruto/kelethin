// msg_save / msg_getPokeName of a few props and monsters (stand-in classes).

unsigned short *textGetString(char *key);
void ustrcpy(unsigned short *dst, unsigned short *src);

#include "../ptrint.h"
#include "gameobject.h"
#include "monsters.h"
int Switch::msg_getPokeName(unsigned short *buf, int n)
{
    ustrcpy(buf, textGetString("FlipSwitch"));
    return 1;
}

int RollDoor::msg_getPokeName(unsigned short *buf, int n)
{
    ustrcpy(buf, textGetString("OpenDoor"));
    return 1;
}

int WeaponRack::msg_getPokeName(unsigned short *buf, int n)
{
    ustrcpy(buf, textGetString("SearchWeaponRack"));
    return 1;
}

int Container::msg_getPokeName(unsigned short *buf, int n)
{
    if (contents & 4)
        ustrcpy(buf, textGetString("Ignite"));
    return 1;
}

extern "C" int strcmp(const char *a, const char *b);
void ustrcpy(unsigned short *dst, char *src);
extern char levelName[];

int DoorSecret::msg_getPokeName(unsigned short *buf, int n)
{
    ustrcpy(buf, " ");
    return strcmp(levelName + 0x51, "cellar1") == 0;
}

int Chest::msg_save(char *buf)
{
    char *start = buf;
    *(int *)buf = parts;
    buf += 4;
    *(short *)buf = gold;
    buf += 2;
    *buf = bomb;
    buf += 1;
    *buf = look;
    buf += 1;
    *(int *)buf = opened;
    buf += 4;
    return buf - start;
}

int Ant::msg_save(char *buf)
{
    char *start = buf;
    buf += Creature::msg_save(buf);
    *(int *)buf = (int)(ptrint)fD0;
    buf += 4;
    return buf - start;
}
