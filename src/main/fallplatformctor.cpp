// FallPlatform's constructor (unit main/Container), on its own: WorldPart's constructor is inlined in it (see
// floorswitchctor.cpp).
#include "worldpartinline.h"

void objectAddToMediumRunList(GameObject *o);

// A platform that falls once triggered; `variant` tells the kinds apart, a "goal" tag marks the one that ends the run.
FallPlatform::FallPlatform(Point3 pos, char **tags, int variant) : WorldPart(pos, 0, tags)
{
    startsPath = variant;
    objectAddToMediumRunList(this);
    if (findTagInt("goal", 0))
        pathEnd = 1;
}
