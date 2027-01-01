// amxObjectInPlayerTrigger (main/script), on its own.
#include "gameobject.h"
#include "trigger.h"

struct __amx;
extern "C" int amx_GetAddr(__amx *amx, int addr, int **phys);
extern "C" int amx_GetString(char *out, int *in);
GameObject *objectFindObject(char *name);
int objectFindObjectByClass(char *name, GameObject **out, int max);

// Whether the named object stands in one of the triggers for players.
int amxObjectInPlayerTrigger(__amx *amx, int *params)
{
    char name[160];
    int *addr;
    amx_GetAddr(amx, params[1], &addr);
    amx_GetString(name, addr);
    GameObject *o = objectFindObject(name);
    if (o) {
        GameObject *found[50];
#ifndef FAYDARK_PC
        objectFindObjectByClass((char *)typeid(Trigger).name, found, 50);
#else
        objectFindObjectByClass((char *)typeid(Trigger).name(), found, 50);
#endif
        for (int i = 0; found[i]; i++) {
            Trigger *t = (Trigger *)found[i];
            if (t->activator != -1 && t->objectInside(o))
                return 1;
        }
    }
    return 0;
}
