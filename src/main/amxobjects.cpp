// Script functions of main/amxAutoPropSetState that act on every object found under a name.
#include "script.h"
#include "creature.h"
#include "autoprop.h"
#include "gameobject.h"
#include "trigger.h"

extern "C" int amx_GetAddr(__amx *amx, int addr, int **out);
extern "C" int amx_GetString(char *dst, int *src);
void objectFindObject(char *name, GameObject **out, int max);
GameObject *objectFindObject(char *name);
void objectRemoveFromGrid(GameObject *obj);
void objectFindObjectByClass(char *name, GameObject **out, int max);

int amxDeleteMonster(__amx *amx, int *params)
{
    char name[0xA0];
    int *addr;
    GameObject *found[0x200];
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(name, addr);
    objectFindObject(name, found, 0x200);
    int i = 0;
    while (found[i]) {
        delete found[i];
        i++;
    }
    return 0;
}

int amxFollowPlayer(__amx *amx, int *params)
{
    char name[0xA0];
    int *addr;
    GameObject *found[0x200];
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(name, addr);
    objectFindObject(name, found, 0x200);
    for (int i = 0; found[i]; i++) {
        if (found[i]->flags & 0x20) {
            Creature *c = (Creature *)found[i];
            c->flags64 |= 0x800000;
            c->charm(-1);
        }
    }
    return 0;
}

int amxStopFollowingPlayer(__amx *amx, int *params)
{
    char name[0xA0];
    int *addr;
    GameObject *found[0x200];
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(name, addr);
    objectFindObject(name, found, 0x200);
    for (int i = 0; found[i]; i++) {
        if (found[i]->flags & 0x20)
            ((Creature *)found[i])->flags64 &= ~0x800000;
    }
    return 0;
}

int amxDeleteObjects(__amx *amx, int *params)
{
    char name[0xA0];
    int *addr;
    GameObject *found[0x19];
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(name, addr);
    objectFindObject(name, found, 0x19);
    int i = 0;
    while (found[i]) {
        delete found[i];
        i++;
    }
    return 0;
}

// Makes every object found under a name follow its path (sets the path-follow bit).
int amxFollowPath(__amx *amx, int *params)
{
    char name[0xA0];
    int *addr;
    GameObject *found[0x200];
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(name, addr);
    objectFindObject(name, found, 0x200);
    for (int i = 0; found[i]; i++) {
        if (found[i]->flags & 0x20)
            ((Creature *)found[i])->flags64 |= 0x8000000;
    }
    return 0;
}

// Stops every object found under a name following a path, leaving it at home where it stands.
int amxStopFollowingPath(__amx *amx, int *params)
{
    char name[0xA0];
    int *addr;
    GameObject *found[0x200];
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(name, addr);
    objectFindObject(name, found, 0x200);
    for (int i = 0; found[i]; i++) {
        if (found[i]->flags & 0x20) {
            Creature *c = (Creature *)found[i];
            c->flags64 &= ~0x8000000;
            c->home = c->pos;
        }
    }
    return 0;
}

// Makes every object found under a name friendly.
int amxFriendly(__amx *amx, int *params)
{
    char name[0xA0];
    int *addr;
    GameObject *found[0x200];
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(name, addr);
    objectFindObject(name, found, 0x200);
    for (int i = 0; found[i]; i++) {
        if (found[i]->flags & 0x20) {
            Creature *c = (Creature *)found[i];
            c->flags64 |= 0x4000000;
            c->flags |= 0x1000000;
        }
    }
    return 0;
}

// Makes every object found under a name unfriendly again.
int amxUnFriendly(__amx *amx, int *params)
{
    char name[0xA0];
    int *addr;
    GameObject *found[0x200];
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(name, addr);
    objectFindObject(name, found, 0x200);
    for (int i = 0; found[i]; i++) {
        if (found[i]->flags & 0x20) {
            ((Creature *)found[i])->flags64 &= ~0x4000000;
            found[i]->flags &= ~0x1000000;
        }
    }
    return 0;
}

// Takes every object found under a name out of the collision grid and hides it.
int amxHideMonster(__amx *amx, int *params)
{
    char name[0xA0];
    int *addr;
    GameObject *found[0x200];
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(name, addr);
    objectFindObject(name, found, 0x200);
    for (int i = 0; found[i]; i++) {
        objectRemoveFromGrid(found[i]);
        if (found[i]->flags & 0x20)
            ((Creature *)found[i])->processing |= 8;
    }
    return 0;
}

// The reverse: puts the objects found under a name back in the grid.
int amxShowMonster(__amx *amx, int *params)
{
    char name[0xA0];
    int *addr;
    GameObject *found[0x200];
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(name, addr);
    objectFindObject(name, found, 0x200);
    for (int i = 0; found[i]; i++) {
        objectUpdateInGrid(found[i]);
        if (found[i]->flags & 0x20)
            ((Creature *)found[i])->processing &= ~8;
    }
    return 0;
}

// Moves every object found under the first name onto the position and heading of the object named second.
int amxMoveMonster(__amx *amx, int *params)
{
    char name[0xA0];
    char target[0xA0];
    int *addr;
    GameObject *found[0x200];
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(name, addr);
    objectFindObject(name, found, 0x200);
    amx_GetAddr(amx, params[2], &addr);
    amx_GetString(target, addr);
    GameObject *dst = objectFindObject(target);
    if (!dst)
        return 0;
    for (int i = 0; found[i]; i++) {
        found[i]->pos = dst->pos;
        found[i]->heading = dst->heading;
        objectUpdateInGrid(found[i]);
    }
    return 0;
}

// Sends a trigger message with the given id to every object found under a name.
int amxTrigger(__amx *amx, int *params)
{
    char name[0xA0];
    int *addr;
    GameObject *found[0x64];
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(name, addr);
    objectFindObject(name, found, 0x64);
    for (int i = 0; found[i]; i++)
        found[i]->msg_trigger(params[2]);
    return 0;
}

// Counts the objects found under a name that aren't dead.
int amxCountLiveObjects(__amx *amx, int *params)
{
    char name[0xA0];
    int *addr;
    GameObject *found[0x80];
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(name, addr);
    objectFindObject(name, found, 0x80);
    int count = 0;
    for (int i = 0; found[i]; i++) {
        if ((found[i]->flags & 0x28) != 0x28)
            count++;
    }
    return count;
}

// Sets the state of every AutoProp found under a name.
int amxAutoPropSetState(__amx *amx, int *params)
{
    char name[0xA0];
    int *addr;
    GameObject *found[0x64];
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(name, addr);
    objectFindObject(name, found, 0x64);
    for (int i = 0; found[i]; i++) {
        if (typeid(*found[i]) == typeid(AutoProp))
            ((AutoProp *)found[i])->setState(params[2]);
    }
    return 0;
}

// Deletes the dead monsters and props anywhere in the level.

// Asks each player trigger whether the named object is inside it.

// Starts an animation on every monster found under a name.
int amxStartNPCAnim(__amx *amx, int *params)
{
    char name[0xA0];
    char obj[0xA0];
    char lump[0xA0];
    int *addr;
    GameObject *found[0x200];
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(obj, addr);
    amx_GetAddr(amx, params[2], &addr);
    amx_GetString(lump, addr);
    amx_GetAddr(amx, params[3], &addr);
    amx_GetString(name, addr);
    objectFindObject(obj, found, 0x200);
    for (int i = 0; found[i]; i++) {
        if (found[i]->flags & 0x20) {
            Creature *c = (Creature *)found[i];
            if (params[4] == -1) {
                animInitState(&c->animation);
                animAdd(&c->animation, (AnimationHeader *)lumpFindResource(lump, name), 6);
                animSetToEnd(&c->animation);
                animResetFramestates(&c->animation);
            } else {
                AnimationHeader *h = (AnimationHeader *)lumpFindResource(lump, name);
                animAddTransitionTo(&c->animation, h, 0.3f, params[4]);
            }
        }
    }
    return 0;
}
