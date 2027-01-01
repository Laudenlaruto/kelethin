// amxReapEnemies (main/script), on its own.
#include "gameobject.h"

struct __amx;

// Takes away the dead monsters and the things that lie about, wherever they are in the level.
int amxReapEnemies(__amx *amx, int *params)
{
    GameObject *found[512];
    Point3 lo(-60000.0f, -60000.0f, -60000.0f);
    Point3 hi(60000.0f, 60000.0f, 60000.0f);
    objectFindInBox(lo, hi, found, 512);
    for (int i = 0; found[i]; i++) {
        GameObject *o = found[i];
        if (!(((o->flags & 8) && (o->flags & 0x20)) || typeid(*o) == typeid(PhProp *) || typeid(*o) == typeid(Prop *) || typeid(*o) == typeid(ItemProp *)))
            continue;
        if (!(o->flags & 0x40))
            delete o;
    }
    return 0;
}
