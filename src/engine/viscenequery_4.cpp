// srs/VISceneQuery.
#include "viscenequery.h"

int VISceneQuery::Clear()
{
    if (found.Clear() < 0)
        return -1;
    return actors.Clear() < 0 ? -1 : 0;
}
