// VIScene actor sprite type.
#include "viscene.h"

VISpriteType VIScene::GetActorSpriteType(ptrint actor) const
{
    return sprites[((VIActor *)actor)->sprite]->type;
}
