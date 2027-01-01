// getDataForAllObjects (main/GameObject), on its own.
#include "gameobject.h"
#include "objectlists.h"

extern ListHead objectGrid[120][120];
extern ListHead ghostObjectGrid[120][120];
extern ListHead offTheGrid_00486890;

// The node at which the iterator stands, 0 at the end.
inline ListNode *current(const ListSafeIterator &it) { return it.back; }

int objGet(GameObject *o, char *buf);

// Whether an object is taken in this pass.
inline bool taken(GameObject *o, int pass, int counted)
{
    if (pass != 0 && (o->flags & 0x3000) && counted % (pass + 1) != 0 && (!(o->flags & 0x2000) || pass != 1))
        return 0;
    return 1;
}

// Writes the records of the objects into `buf` one after the other and returns the bytes it took, or -1 when they do not fit. The first pass takes all;
// the later ones leave out more and more of those that can be spared (0x3000). *count is how many it took, *spared how many could be spared and *left
// how many it left out.
int getDataForAllObjects(char *buf, int size, int *count, int pass, int *spared, int *left)
{
    char *start;
    ListNode *n;
    int x, y;
    int counted = 0;
    int skipped = 0;
    start = buf;
    *count = 0;
    for (y = 0; y < 120; y++) {
        for (x = 0; x < 120; x++) {
            for (ListSafeIterator it(&objectGrid[y][x], 0); (n = current(it)) != 0; it.next()) {
                GameObject *o = (GameObject *)n->object;
                if (o->flags & 0x4000)
                    continue;
                if (userFilterFunction && userFilterFunction(o->name))
                    continue;
                if (o->flags & 0x3000)
                    counted++;
                if (taken(o, pass, counted)) {
                    (*count)++;
                    buf += objGet(o, buf);
                    if (buf - start >= size - 512)
                        return -1;
                } else {
                    skipped++;
                }
            }
        }
    }
    for (y = 0; y < 120; y++) {
        for (x = 0; x < 120; x++) {
            for (ListSafeIterator it(&ghostObjectGrid[y][x], 0); (n = current(it)) != 0; it.next()) {
                GameObject *o = (GameObject *)n->object;
                if (o->flags & 0x4000)
                    continue;
                if (userFilterFunction && userFilterFunction(o->name))
                    continue;
                if (o->flags & 0x3000)
                    counted++;
                if (taken(o, pass, counted)) {
                    (*count)++;
                    buf += objGet(o, buf);
                    if (buf - start >= size - 512)
                        return -1;
                } else {
                    skipped++;
                }
            }
        }
    }
    for (ListSafeIterator it(&offTheGrid_00486890, 0); (n = current(it)) != 0; it.next()) {
        GameObject *o = (GameObject *)n->object;
        if (o->flags & 0x4000)
            continue;
        if (userFilterFunction && userFilterFunction(o->name))
            continue;
        if (o->flags & 0x3000)
            counted++;
        if (taken(o, pass, counted)) {
            (*count)++;
            buf += objGet(o, buf);
            if (buf - start >= size - 512)
                return -1;
        } else {
            skipped++;
        }
    }
    *spared = counted;
    *left = skipped;
    return buf - start;
}
