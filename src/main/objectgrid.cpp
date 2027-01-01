// objectUpdateInGrid and objectAddToGrid (main/GameObject), on their own with the few declarations they need: in
// isolated.cpp their code changed with the names other functions there declare (header fragility,
// docs/matching-notes.md).

class GameObject;
struct ListHead;
struct __listNode;
__listNode *listOnewayLink(ListHead *a, ListHead *b, void *obj);

// The grid cell lists, and the object seen through its grid node, flags and position, as in gameobject.h.
struct GridNode {
    GridNode *next;             // 0x00
    GridNode *prev;             // 0x04: previous node, or the cell's head
    GridNode *partner;          // 0x08
};
struct GridHead {
    GridNode *first;
};
struct GridObject {
#ifdef FAYDARK_PC
    char pad00[0x18];           // the table of virtual functions comes first
#else
    char pad00[8];
#endif
    GridNode *gridNode;         // 0x08
    int flags;                  // 0x0C
    float x;                    // 0x10
    float y;                    // 0x14
};
extern GridHead objectGrid[120][120];
extern GridHead ghostObjectGrid[120][120];
extern GridHead offTheGrid_00486890;

void objectUpdateInGrid(GameObject *o)
{
    GridObject *obj = (GridObject *)o;
    GridNode *n = obj->gridNode->partner;
    n->prev->next = n->next;
    if (n->next)
        n->next->prev = n->prev;
    int x = ((int)obj->x + 0x3C00) >> 8;
    int y = ((int)obj->y + 0x3C00) >> 8;
    GridHead *head;
    if (x >= 0 && x < 120 && y >= 0 && y < 120) {
        if (obj->flags & 0x800)
            head = &ghostObjectGrid[y][x];
        else
            head = &objectGrid[y][x];
    } else {
        head = &offTheGrid_00486890;
    }
    n->next = head->first;
    n->prev = (GridNode *)head;
    head->first = n;
    if (n->next)
        n->next->prev = n;
}

void objectAddToGrid(GameObject *o)
{
    GridObject *obj = (GridObject *)o;
    int x = ((int)obj->x + 0x3C00) >> 8;
    int y = ((int)obj->y + 0x3C00) >> 8;
    GridHead *head;
    if (!(obj->flags & 2) && x >= 0 && x < 120 && y >= 0 && y < 120) {
        if (obj->flags & 0x800)
            head = &ghostObjectGrid[y][x];
        else
            head = &objectGrid[y][x];
    } else {
        head = &offTheGrid_00486890;
    }
    listOnewayLink((ListHead *)head, (ListHead *)&obj->gridNode, o);
}
