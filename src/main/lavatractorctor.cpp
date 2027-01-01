// LavaTractor::LavaTractor (unit main/LavaTractor), on its own.
#include "lavatractor.h"

LavaTractor::LavaTractor(Point3 at, short ang, char **tags) : LavaVehicle(at, ang, tags)
{
    Reset(0);
}
