// objectGetSaveData (main/GameObject), on its own.
#include "gameobject.h"
#include "objectlists.h"

extern "C" void *memcpy(void *, const void *, __SIZE_TYPE__);

// What stands before the objects' records.
struct ObjectsHeader {
    short count;                // 0x00
    short version;              // 0x02
    int pool;                   // 0x04: where the strings begin
};

// Saves the objects into `buf`: a header, their records and the strings. When it does not fit into `size` it tries again and leaves out more of those that
// can be spared. Returns the bytes it took, -1 when nothing more can be left out and -2 when it is too much for the room here.
int objectGetSaveData(char *buf, int size)
{
    int count;
    int left;
    int spared;
    char pool[5008];
    char data[52000];
    int used, strings;
    int pass = -1;
    do {
        do {
            pass++;
            poolStart = pool;
            poolEnd = pool;
            spared = 0;
            left = 0;
            used = getDataForAllObjects(data, sizeof(data), &count, pass, &left, &spared);
        } while (used == -1);
        if (used > (int)sizeof(data))
            return -2;
        strings = poolEnd - poolStart;
        if (strings >= 5000)
            return -2;
    } while (used + strings + 8 > size && left >= pass);
    if (left && pass >= left)
        return -1;
    memcpy(buf + 8, data, used);
    memcpy(buf + 8 + used, pool, strings);
    ObjectsHeader *h = (ObjectsHeader *)buf;
    h->count = count;
    h->version = 1;
    h->pool = used + 8;
    poolStart = buf + used + 8;
    poolEnd = poolStart + strings;
    while ((poolEnd - buf) & 3)
        poolEnd++;
    return poolEnd - buf;
}
