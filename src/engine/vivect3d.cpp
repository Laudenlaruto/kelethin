// VIVect3D: length and angles in double precision.

#define VIVECT3D_OPERATORS
#define VIVECT3D_COPY
#include "vimath.h"

extern "C" {
double sqrt(double x);
double sin(double x);
double cos(double x);
double atan2(double y, double x);
}

int VIVect3D::Normalize()
{
    double magnitude = x * x + y * y + z * z;
    if (magnitude != 0.0) {
        double scale = 1.0 / sqrt(magnitude);
        x *= scale;
        y *= scale;
        z *= scale;
        return 1;
    }
    return 0;
}

double VIVect3D::NormalizeMagn()
{
    double magnitude = x * x + y * y + z * z;
    if (magnitude != 0.0) {
        magnitude = sqrt(magnitude);
        double scale = 1.0 / magnitude;
        x *= scale;
        y *= scale;
        z *= scale;
    }
    return magnitude;
}

double VIVect3D::Distance(const VIVect3D &v) const
{
    VIVect3D d(*this);
    d -= v;
    return sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
}

double VIVect3D::DistanceSquared(const VIVect3D &v) const
{
    VIVect3D d(*this);
    d -= v;
    return d.x * d.x + d.y * d.y + d.z * d.z;
}

void VIVect3D::HPR(double h, double p, double r)
{
    x = sin(h) * cos(p);
    y = -sin(p);
    z = cos(h) * cos(p);
}

void VIVect3D::HPR(double *h, double *p, double *r) const
{
    *h = atan2(x, z);
    *p = -atan2(y, sqrt(x * x + z * z));
    *r = 0.0;
}
