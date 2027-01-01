// FloorSwitch's constructor (unit main/Container), on its own: it has WorldPart's constructor inlined, which container.cpp
// cannot do without dropping the out-of-line copy.
#include "worldpartinline.h"

void objectAddToMediumRunList(GameObject *o);

FloorSwitch::FloorSwitch(Point3 pos, char **tags) : WorldPart(pos, 0, tags)
{
    objectAddToMediumRunList(this);
}
