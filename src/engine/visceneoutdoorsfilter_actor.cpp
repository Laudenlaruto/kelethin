// VISceneOutdoorsFilter: actors without the indoor flag pass.
#include "viscenefilter.h"
#include "viactor.h"

int VISceneOutdoorsFilter::FilterActor(VIScene &scene, ptrint actor)
{
    if (((((VIActor *)actor)->flags >> 3) & 1) == 0)
        return 1;
    return 0;
}
