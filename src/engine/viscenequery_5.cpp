// srs/VISceneQuery: initialisation.
#include "viscenequery.h"

int VISceneQuery::Init(int n)
{
    limit = n;
    if (found.Init(n) < 0)
        return -1;
    return actors.Init(limit + 1) < 0 ? -1 : 0;
}
