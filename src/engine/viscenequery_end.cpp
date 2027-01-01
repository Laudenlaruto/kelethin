// srs/VISceneQuery: collecting the query's results, ordered by distance.
#include "viscenequery.h"

int VISceneQuery::EndQuery()
{
    for (int i = actors.Begin(); i != actors.End(); i = actors.Next(i))
        found.Add(actors[i]);
    return 0;
}
