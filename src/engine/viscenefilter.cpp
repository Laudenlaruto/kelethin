// srs/VISceneFilter.

#include "viscenefilter.h"

int VISceneFilter::FilterActor(VIScene &scene, ptrint actor)
{
    return actor == mask;
}

int VISceneFilter::Init()
{
    mask = -1;
    actor = -1;
    sprite = -1;
    attachment = -1;
    return 0;
}

int VISceneFilter::Init(ptrint a)
{
    mask = a;
    actor = -1;
    sprite = -1;
    attachment = -1;
    return 0;
}
