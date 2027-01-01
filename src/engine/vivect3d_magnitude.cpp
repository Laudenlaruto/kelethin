// VIVect3D: its length.

#include "vimath.h"

extern "C" double sqrt(double x);

double VIVect3D::Magnitude() const
{
    return sqrt(x * x + y * y + z * z);
}
