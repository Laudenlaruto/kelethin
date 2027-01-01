// VIWorld: an empty one, two kilometres wide.
#define VIWORLD_CTOR
#include "viworld.h"
#include "viscene.h"

VIWorld::VIWorld()
{
    bounds.min.Set(-1000.0f, -1000.0f, -1000.0f);
    bounds.max.Set(1000.0f, 1000.0f, 1000.0f);
    rows = 1;
    columns = 1;
    size = 2000.0f;
    origin.Set(0.0f, 0.0f, 0.0f);
    cells = 4;
}
