// GameObject's constructor (main/GameObject), on its own.
#include "../ptrint.h"
#include "gameobject.h"
#include "resource.h"
#include "objectlists.h"

extern ListHead objectGrid[120][120];
extern ListHead ghostObjectGrid[120][120];
extern ListHead offTheGrid_00486890;
extern int resourceFrame;
void objectAddString(char *s, GameObject *o);

// The `index`th name of an object among its tags ("name=..."), 0 for none (as findTagString).
inline char *nameTag(GameObject *o, int index)
{
    if (!o->tags)
        return 0;
    for (char *p = "name"; *p; p++) {
        int c = *p;
        int d = c;
        if (isupper(c))
            d = c + 32;
        *p = d;
    }
    for (int i = 0; o->tags[i]; i++) {
        if (strncmp(o->tags[i], "name", strlen("name")) == 0) {
            char *v = o->tags[i] + strlen("name");
            if (*v == '=' && index-- == 0)
                return v + 1;
        }
    }
    return 0;
}

// Finds the resources of an object, once for all objects that have the same (as setResource).
inline void loadResources(GameObject *o, GameObject::resourceMap *map)
{
    o->resources = map;
    if (!map)
        return;
    if ((ptrint)map->anim != resourceFrame) {
        for (int i = 1; o->resources[i].id; i++)
            o->resources[i].anim = (AnimData *)lumpFindResource((char *)o->resources[0].id, (char *)o->resources[i].id);
        o->resources->anim = (AnimData *)(ptrint)resourceFrame;
    }
}

// The list of the place in the grid where an object stands.
inline ListHead *gridList(GameObject *o)
{
    int x = ((int)o->pos.x + 0x3C00) >> 8;
    int y = ((int)o->pos.y + 0x3C00) >> 8;
    ListHead *head;
    if (!(o->flags & 2) && x >= 0 && x < 120 && y >= 0 && y < 120) {
        if (o->flags & 0x800)
            head = &ghostObjectGrid[y][x];
        else
            head = &objectGrid[y][x];
    } else {
        head = &offTheGrid_00486890;
    }
    return head;
}

// Puts an object into the list of the place in the grid where it stands now, or `off` the grid (as objectUpdateInGrid).
inline void updateInGrid(GameObject *o, bool off)
{
    ListNode *n = o->list08.first->partner;
    n->prev->next = n->next;
    if (n->next)
        n->next->prev = n->prev;
    ListHead *head;
    if (off)
        head = &offTheGrid_00486890;
    else
        head = gridList(o);
    n->next = head->first;
    n->prev = (ListNode *)head;
    head->first = n;
    if (n->next)
        n->next->prev = n;
}

GameObject::GameObject(Point3 at, resourceMap *res, char **t)
{
    radius = 24.0f;
    height = 72.0f;
    flags = 0;
    c28 = 25;
    c29 = 73;
    pos = at;
    name = 0;
    loadResources(this, res);
    listOnewayLink(gridList(this), &list08, this);
    if (findTagInt("hide", 0)) {
        updateInGrid(this, true);
    }
    tags = t;
    seed = syncRand();
    for (int i = 0;; i++) {
        if (!nameTag(this, i))
            break;
        objectAddString(nameTag(this, i), this);
    }
}
