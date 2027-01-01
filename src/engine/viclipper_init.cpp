// VIClipper::Init.
#include "viclipstack.h"

class VIVect3;

int VIClipper::Init(int n)
{
    if (first.Init(n) < 0)
        return -1;
    return second.Init(n) < 0 ? -1 : 0;
}
