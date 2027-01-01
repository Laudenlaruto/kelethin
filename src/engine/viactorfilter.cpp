// Small accessors of srs/VIActorFilter.
#include "viscenefilter.h"

class VIScene;

int VIActorFilter::Init(ptrint a0)
{
    mask = a0;
    return 0;
}

int VIActorFilter::Init()
{
    mask = -1;
    return 0;
}

int VIActorFilter::FilterActor(VIScene &a0, ptrint a1)
{
    return a1 == mask;
}
