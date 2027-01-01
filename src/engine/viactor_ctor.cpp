// VIActor: the constructor.
#define VIMATRIX44_CTOR
#include "viactor.h"

VIActor::VIActor()
{
    flags = 0;
    sprite = -1;
    resource = 0;
    transfer = -1;
    stamp = 0;
    id = 0;
    firstOccup = -1;
    lastOccup = -1;
}
