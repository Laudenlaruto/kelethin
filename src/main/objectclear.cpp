// objectClear (main/GameObject), on its own.
#include "gameobject.h"
#include "objectlists.h"

extern ListHead objectGrid[120][120];
extern ListHead ghostObjectGrid[120][120];
extern ListHead offTheGrid_00486890;

// The node at which the iterator stands, 0 at the end.
inline ListNode *current(const ListSafeIterator &it) { return it.back; }

// Deletes what is on the list for it.
inline void deleteListed(int ignore)
{
    ListNode *n;
    for (ListSafeIterator it(&deleteList, ignore); (n = current(it)) != 0; it.next()) {
        GameObject *o = (GameObject *)n->object;
        if (o)
            delete o;
    }
}

// Deletes every object and forgets the names.
void objectClear()
{
    lastNmBlocksFree = 100000;
    objectKillingEveryone = 1;
    slowListCycle = 0;
    mediumListCycle = 0;
    deleteListed(objectIgnoreFlags);
    ListNode *n;
    int x, y;
    for (y = 0; y < 120; y++) {
        for (x = 0; x < 120; x++) {
            for (ListSafeIterator it(&objectGrid[y][x], 0); (n = current(it)) != 0; it.next()) {
                GameObject *o = (GameObject *)n->object;
                if (o)
                    delete o;
            }
        }
    }
    for (y = 0; y < 120; y++) {
        for (x = 0; x < 120; x++) {
            for (ListSafeIterator it(&ghostObjectGrid[y][x], 0); (n = current(it)) != 0; it.next()) {
                GameObject *o = (GameObject *)n->object;
                if (o)
                    delete o;
            }
        }
    }
    for (ListSafeIterator it(&offTheGrid_00486890, 0); (n = current(it)) != 0; it.next()) {
        GameObject *o = (GameObject *)n->object;
        if (o)
            delete o;
    }
    objectStrings = 0;
    for (int i = 0; i < 512; i++) {
        stringHash[i] = 0;
        objectHash[i] = 0;
    }
    objectKillingEveryone = 0;
}
