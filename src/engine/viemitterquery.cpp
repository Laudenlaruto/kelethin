// srs/VIEmitterQuery.
#include "viscenequery.h"

int VIEmitterQuery::Init(int count, VISpriteType spriteType)
{
    type = spriteType;
    limit = count;
    actor = -1;
    sprite = -1;
    return entries.Init(count) < 0 ? -1 : 0;
}
