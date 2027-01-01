// srs/VIEmitterQuery: clearing.
#include "viscenequery.h"

int VIEmitterQuery::Clear()
{
    actor = -1;
    sprite = -1;
    return entries.Clear() < 0 ? -1 : 0;
}
