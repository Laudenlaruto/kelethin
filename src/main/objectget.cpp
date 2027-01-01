// objGet (main/GameObject), on its own.
#include "../ptrint.h"
#include "gameobject.h"
#include "objectlists.h"


// Puts a string into the pool of the save, once only; returns where it stands there, 0 for none.
inline int poolAdd(const char *s)
{
    char *at = poolStart;
    if (!at || !s)
        return 0;
    int len;
    while (at != poolEnd) {
        len = *at + 1;
        at++;
        if (*at == *s && strcmp(at, s) == 0)
            return at - poolStart;
        at += len;
    }
    len = strlen(s);
    *at = len;
    at++;
    strcpy(at, s);
    poolEnd += len + 2;
    return at - poolStart;
}

// The record of an object: [name][size][heading][x y z][its tags, 0], then what the object itself saves.
struct ObjectRecord {
    int name;                   // 0x00: where its name stands in the pool
    short size;                 // 0x04
    short heading;              // 0x06
    float x, y, z;              // 0x08
    FILE_POINTER(char) tags[1]; // 0x14: numbers of the pool too
};

// Writes an object's record into `buf`; returns the bytes it took.
int objGet(GameObject *o, char *buf)
{
    char *start = buf;
    ObjectRecord *r = (ObjectRecord *)buf;
    const char *name = o->name;
    if (!name) {
#ifdef FAYDARK_PC
        name = typeid(*o).name();
#else
        name = typeid(*o).name;
#endif
        while (*name >= '0' && *name <= '9')
            name++;
        r->name = poolAdd(name);
    } else {
        char part[512];
        int i;
        for (i = 0; name[i] && name[i] != ';' && name[i] != ','; i++)
            part[i] = name[i];
        part[i] = 0;
        r->name = poolAdd(part);
    }
    r->x = o->pos.x;
    r->heading = o->heading;
    r->y = o->pos.y;
    r->z = o->pos.z;
    int n = 0;
    if (o->tags) {
        for (; o->tags[n]; n++)
#ifdef FAYDARK_PC
            r->tags[n].at = poolAdd(o->tags[n]);
#else
            r->tags[n] = (char *)poolAdd(o->tags[n]);
#endif
    }
    r->tags[n] = 0;
    buf = (char *)(((ptrint)&r->tags[n + 1] + 7) & ~7);
    buf += o->msg_save(buf);
    buf = (char *)(((ptrint)buf + 3) & ~3);
    r->size = buf - start;
    return buf - start;
}
