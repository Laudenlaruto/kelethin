// srs/VIQuatD: double-precision quaternions (doubles are soft-float here: dpmul, dpsub, sin, cos...).
#define VIVECT3D_OPERATORS
#include "vimath.h"

// Retail's soft-float calls keep a `nop` in their delay slot: this unit was assembled without the assembler's delay-slot
// filling, which `.set nomove` reproduces. The directive applies to the function that follows it.
#ifdef FAYDARK_PC
#define NOMOVE
#else
#define NOMOVE __asm__(".set nomove");
#endif

// The Euler angles (z, x, y order) of this rotation.
void VIQuatD::ConvertTo(VIVect3D &v) const
{
    VIMatrix44D m;
    m.Rotate(*this);
    m.ConvertToEulerZXY(v);
}

// this = a * b (Hamilton product).
NOMOVE
void VIQuatD::Mul(const VIQuatD &a, const VIQuatD &b)
{
    x = b.y * a.z - b.z * a.y + b.w * a.x + b.x * a.w;
    y = b.z * a.x - b.x * a.z + b.w * a.y + b.y * a.w;
    z = b.x * a.y - b.y * a.x + b.w * a.z + b.z * a.w;
    w = b.w * a.w - b.x * a.x - b.y * a.y - b.z * a.z;
}

// The conjugate of q: the vector part negated.
NOMOVE
void VIQuatD::Conjugate(const VIQuatD &q)
{
    x = -q.x;
    y = -q.y;
    z = -q.z;
    w = q.w;
}

NOMOVE
int VIQuatD::Normalize()
{
    double m = x * x + y * y + z * z + w * w;
    if (m != 0.0) {
        double s = 1.0 / sqrt(m);
        x = x * s;
        y = y * s;
        z = z * s;
        w = w * s;
        return 1;
    }
    return 0;
}

// The inverse of a unit quaternion: its conjugate.
NOMOVE
void VIQuatD::InvertUnit(const VIQuatD &q)
{
    x = -q.x;
    y = -q.y;
    z = -q.z;
    w = q.w;
}

// The inverse of q: its conjugate, normalized.
NOMOVE
int VIQuatD::Invert(const VIQuatD &q)
{
    x = -q.x;
    y = -q.y;
    z = -q.z;
    w = q.w;
    return Normalize();
}

// The rotation of `angle` radians around the x axis.
NOMOVE
void VIQuatD::RotateX(double angle)
{
    double h = angle * 0.5;
    x = sin(h);
    y = 0.0;
    z = 0.0;
    w = cos(h);
}

// The rotation of `angle` radians around the y axis.
NOMOVE
void VIQuatD::RotateY(double angle)
{
    x = 0.0;
    double h = angle * 0.5;
    y = sin(h);
    z = 0.0;
    w = cos(h);
}

// The rotation of `angle` radians around the z axis.
NOMOVE
void VIQuatD::RotateZ(double angle)
{
    x = 0.0;
    y = 0.0;
    double h = angle * 0.5;
    z = sin(h);
    w = cos(h);
}

// Half-angle sin/cos products, the same arithmetic as the float VIQuat::ConvertFrom. Hoisting &v.y/&v.z reproduces retail's
// pointer registers and its spilled `this`.
NOMOVE
void VIQuatD::ConvertFrom(const VIVect3D &v)
{
    const double *py = &v.y, *pz = &v.z;
    double sa = sin(v.x * 0.5);
    double ca = cos(v.x * 0.5);
    double sb = sin(*py * 0.5);
    double cb = cos(*py * 0.5);
    double sc = sin(*pz * 0.5);
    double cc = cos(*pz * 0.5);
    x = sa * cb * sc + ca * sb * cc;
    y = -ca * sb * sc + sa * cb * cc;
    z = -sa * sb * cc + ca * cb * sc;
    w = ca * cb * cc + sa * sb * sc;
}

// Same shape as the float VIQuat::Slerp; the negated branch negates sin(t * omega) before scaling by 1/sin(omega).
NOMOVE
void VIQuatD::Slerp(const VIQuatD &a, const VIQuatD &b, double t)
{
    double cosom = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    double k0;
    double k1;
    if (cosom > 0.0) {
        if (1.0 - cosom > 0.0001) {
            double omega = acos(cosom);
            double s = 1.0 / sin(omega);
            k0 = sin((1.0 - t) * omega) * s;
            k1 = sin(t * omega) * s;
        } else {
            k0 = 1.0 - t;
            k1 = t;
        }
    } else {
        cosom = -cosom;
        if (1.0 - cosom > 0.0001) {
            double omega = acos(cosom);
            double s = 1.0 / sin(omega);
            k0 = sin((1.0 - t) * omega) * s;
            k1 = -sin(t * omega) * s;
        } else {
            k0 = 1.0 - t;
            k1 = -t;
        }
    }
    x = a.x * k0 + b.x * k1;
    y = a.y * k0 + b.y * k1;
    z = a.z * k0 + b.z * k1;
    w = a.w * k0 + b.w * k1;
}

// The Hamilton product this * q, the same arithmetic as Mul.
NOMOVE
VIQuatD VIQuatD::operator*(const VIQuatD &q) const
{
    return VIQuatD(q.y * z - q.z * y + q.w * x + q.x * w,
                   q.z * x - q.x * z + q.w * y + q.y * w,
                   q.x * y - q.y * x + q.w * z + q.z * w,
                   q.w * w - q.x * x - q.y * y - q.z * z);
}

// The vector rotated by this unit quaternion, conjugate(q) * (v, 0) * q.
NOMOVE
void VIQuatD::UnitRotate(const VIVect3D &v, VIVect3D &out) const
{
    VIQuatD conj;
    VIQuatD t;
    VIQuatD r;
    VIQuatD p;
    conj.Conjugate(*this);
    p.Set(v.x, v.y, v.z, 0.0);
    t.Mul(conj, p);
    r.Mul(t, *this);
    out[0] = r[0];
    out[1] = r[1];
    out[2] = r[2];
}
