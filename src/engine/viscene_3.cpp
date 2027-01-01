// srs/VIScene.
#include "viscene.h"

VISpriteType VIScene::GetSpriteType(int index)
{
    return Sprite(index)->type;
}

int VIScene::SetPortals(int enable)
{
    if (!enable)
        flags |= 1;
    else
        flags &= ~1;
    return 0;
}
