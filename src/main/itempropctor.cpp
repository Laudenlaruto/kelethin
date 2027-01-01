// ItemProp's constructor for levels (main/Prop), on its own; that of Prop stands expanded in it.
#include "gameobject.h"
#include "resource.h"

void objectUpdateInGrid(GameObject *o);
void objectAddToRunList(GameObject *o);
void matMakeTransYaw(Matrix34 *m, Point3 at, short yaw);

// The constructor of Prop as prop.cpp has it.
inline Prop::Prop(Point3 at, short h, char **tags) : GameObject(at, 0, tags)
{
    flags |= 0x1809;
    objectUpdateInGrid(this);
    heading = h;
    propFlags |= 1;
    radius = 4.0f;
    matMakeTransYaw(&matrix, pos, h + 0x4000);
}

// An item that a level puts down: the one that its "item" tag names, or a healing potion.
ItemProp::ItemProp(Point3 at, short h, char **tags) : Prop(at, h, tags)
{
    if (findTagString("item", 0))
        item::create(findTagString("item", 0), &contents, -1, 0);
    else
        item::create("healingpotion", &contents, -1, 0);
    strcpy(lumpName, "equipmnt.lmp");
    strcpy(modelName, item::globalItem[item::getProxyMeshId(&contents)].name0);
    strcpy(textureName, item::globalItem[item::getProxyMeshId(&contents)].name1);
    model = (_modelHeader *)lumpFindResource(lumpName, modelName);
    texture = (_texture *)lumpFindResource(lumpName, textureName);
    parts = -1;
    flags |= 0x102000;
    flags &= ~0x1800;
    if (contents.flags & 0x8000000000LL)
        flags &= ~0x3000;
    objectUpdateInGrid(this);
    matMakeTransYaw(&matrix, pos, heading + 0x4000);
}
