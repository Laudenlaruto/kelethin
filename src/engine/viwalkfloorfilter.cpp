// Small members of srs/VIWalkFloorFilter.
#include "viscene.h"
#include "viscenefilter.h"

int VIWalkFloorFilter::FilterActor(VIScene &a0, ptrint a1)
{
    return a0.GetActorSpriteType(a1) == 5;
}
