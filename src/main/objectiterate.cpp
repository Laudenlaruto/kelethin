// objectIterateGrid and objectIterateRunLists (main/GameObject), on its own.
#include "gameobject.h"
#include "objectlists.h"

extern ListHead objectGrid[120][120];
extern ListHead ghostObjectGrid[120][120];
extern ListHead offTheGrid_00486890;

// The node at which the iterator stands, 0 at the end.
inline ListNode *current(const ListSafeIterator &it) { return it.back; }

// Calls f with every object that stands somewhere: those of the grid, those of the ghosts' grid and those off the grid.
void objectIterateGrid(void (*f)(GameObject *))
{
    ListNode *n;
    int x, y;
    for (y = 0; y < 120; y++) {
        for (x = 0; x < 120; x++) {
            for (ListSafeIterator it(&objectGrid[y][x], objectIgnoreFlags); (n = current(it)) != 0; it.next()) {
                f((GameObject *)n->object);
            }
        }
    }
    for (y = 0; y < 120; y++) {
        for (x = 0; x < 120; x++) {
            for (ListSafeIterator it(&ghostObjectGrid[y][x], objectIgnoreFlags); (n = current(it)) != 0; it.next()) {
                f((GameObject *)n->object);
            }
        }
    }
    for (ListSafeIterator it(&offTheGrid_00486890, objectIgnoreFlags); (n = current(it)) != 0; it.next()) {
        f((GameObject *)n->object);
    }
}

// Calls f with every object that runs: in each frame, in one of 15 and in one of 60.
void objectIterateRunLists(void (*f)(GameObject *))
{
    ListNode *n;
    for (ListSafeIterator it(&runList, objectIgnoreFlags); (n = current(it)) != 0; it.next()) {
        f((GameObject *)n->object);
    }
    for (int i = 0; i < 15; i++) {
        for (ListSafeIterator it(&mediumRunList[i], objectIgnoreFlags); (n = current(it)) != 0; it.next()) {
            f((GameObject *)n->object);
        }
    }
    for (int i = 0; i < 60; i++) {
        for (ListSafeIterator it(&slowRunList[i], objectIgnoreFlags); (n = current(it)) != 0; it.next()) {
            f((GameObject *)n->object);
        }
    }
}
