// Small members of srs/VIActor.
#include "viactor.h"

void VIActor::CalcObjectToWorld()
{
    matrix.Transform(rotation, scale, location);
}
