// item::dropItem (main/item), on its own.
#include "gameobject.h"
#include "creature.h"
#include "vec.h"

// Puts the item `name` into the world over `pos`.
void item::dropItem(Point3 pos, char *name)
{
    description d;
    create(name, &d, -1, 0);
    new (blockAlloc(sizeof(PhProp))) PhProp(pos + Point3(0.0f, 0.0f, 36.0f), "equipmnt.lmp", globalItem[getProxyMeshId(&d)].name0, globalItem[getProxyMeshId(&d)].name1, 1, 0x441, &d, 1.0f);
}
