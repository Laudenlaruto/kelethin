// The world and the height of its floor, for the files that need no more than that. The props are in gameobject.h.
#ifndef PROP_H
#define PROP_H

#include "item.h"

void *blockAlloc(int size);     // mem.h

struct _worldHeader;
extern _worldHeader *world;
float worldFindHeight(_worldHeader *w, Point3 at, float maxDelta);

#endif
