// srs/VIMatrix44D: the double-precision 4x4 matrix (soft-float: dpmul, dpadd...).
#define VIVECT3D_OPERATORS
#include "vimath.h"

// Retail's soft-float calls keep a `nop` in their delay slot (see viquatd.cpp): `.set nomove` reproduces it for the next function.
#ifdef FAYDARK_PC
#define NOMOVE
#else
#define NOMOVE __asm__(".set nomove");
#endif

VIMatrix44D::VIMatrix44D()
{
    Zero();
}

NOMOVE
VIMatrix44D::VIMatrix44D(const VIMatrix44D &m)
{
    row[0] = m.row[0];
    row[1] = m.row[1];
    row[2] = m.row[2];
    row[3] = m.row[3];
}

NOMOVE
VIMatrix44D &VIMatrix44D::operator=(const VIMatrix44D &m)
{
    row[0] = m.row[0];
    row[1] = m.row[1];
    row[2] = m.row[2];
    row[3] = m.row[3];
    return *this;
}

NOMOVE
VIMatrix44D &VIMatrix44D::operator=(const VIMatrix44 &m)
{
    const VIVect4 *m1 = &m.row[1], *m2 = &m.row[2], *m3 = &m.row[3];
    VIVect4D *d1 = &row[1], *d2 = &row[2], *d3 = &row[3];
    row[0].x = m.row[0].x;
    row[0].y = m.row[0].y;
    row[0].z = m.row[0].z;
    row[0].w = m.row[0].w;
    d1->x = m1->x;
    d1->y = m1->y;
    d1->z = m1->z;
    d1->w = m1->w;
    d2->x = m2->x;
    d2->y = m2->y;
    d2->z = m2->z;
    d2->w = m2->w;
    d3->x = m3->x;
    d3->y = m3->y;
    d3->z = m3->z;
    d3->w = m3->w;
    return *this;
}

VIMatrix44D::~VIMatrix44D()
{
}

// A `double z = 0.0` local puts the zero in v0 like retail. The scheduler emits the last source store of each row first, so each
// row is written rotated: y,z,w,x for row 0 (retail x,y,z,w) and x,y,z,w for rows 1..3 (retail w,x,y,z).
NOMOVE
void VIMatrix44D::Transpose()
{
    for (int i = 0; i < 4; i++)
        for (int j = i; j < 4; j++) {
            double t = row[i][j];
            row[i][j] = row[j][i];
            row[j][i] = t;
        }
}

void VIMatrix44D::Transpose(const VIMatrix44D &m)
{
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            row[j][i] = m.row[i][j];
}

static inline double AbsD(double v)
{
    return v >= 0.0 ? v : 0.0 - v;
}

static inline void ScaleRow(VIVect4D &out, const VIVect4D &v, double f)
{
    out.x = v.x * f;
    out.y = v.y * f;
    out.z = v.z * f;
    out.w = v.w * f;
}

static inline void AddScaledRow(VIVect4D &out, const VIVect4D &v, double f)
{
    out.x += v.x * f;
    out.y += v.y * f;
    out.z += v.z * f;
    out.w += v.w * f;
}

static inline VIVect4D &operator*=(VIVect4D &v, double f)
{
    v.x *= f;
    v.y *= f;
    v.z *= f;
    v.w *= f;
    return v;
}

static inline void ClearRow(VIVect4D &v)
{
    v.x = 0.0;
    v.y = 0.0;
    v.z = 0.0;
    v.w = 0.0;
}

// Gauss and Jordan with a choice of the row: a becomes the identity and this the inverse. -1 when there is none.
// Before SwapRows(): retail does not expand it here.
NOMOVE
int VIMatrix44D::Invert(const VIMatrix44D &m)
{
    VIMatrix44D a(m);
    int i, j;
    ClearRow(row[0]);
    ClearRow(row[1]);
    ClearRow(row[2]);
    ClearRow(row[3]);
    row[0].x = 1.0;
    row[1].y = 1.0;
    row[2].z = 1.0;
    row[3].w = 1.0;
    for (i = 0; i < 4; i++) {
        int best = i;
        double pivot = a.row[i][i];
        double largest = AbsD(pivot);
        for (j = i + 1; j < 4; j++) {
            double value = a.row[j][i];
            double size = AbsD(value);
            if (size > largest) {
                largest = size;
                pivot = value;
                best = j;
            }
        }
        if (pivot == 0.0)
            return -1;
        a.SwapRows(i, best);
        SwapRows(i, best);
        double share = 1.0 / pivot;
        a.row[i] *= share;
        row[i] *= share;
        for (j = 0; j < 4; j++) {
            if (j != i) {
                share = 0.0 - a.row[j][i];
                AddScaledRow(a.row[j], a.row[i], share);
                AddScaledRow(row[j], row[i], share);
            }
        }
    }
    return 0;
}

void VIMatrix44D::SwapRows(int i, int j)
{
    VIVect4D t;
    t = row[i];
    row[i] = row[j];
    row[j] = t;
}

void VIMatrix44D::Store(double *p) const
{
    for (int i = 0; i < 4; i++) {
        *p++ = row[i].x;
        *p++ = row[i].y;
        *p++ = row[i].z;
        *p++ = row[i].w;
    }
}

void VIMatrix44D::Identity()
{
    Zero();
    row[0].x = 1.0;
    row[1].y = 1.0;
    row[2].z = 1.0;
    row[3].w = 1.0;
}

void VIMatrix44D::Zero()
{
    ClearRow(row[0]);
    ClearRow(row[1]);
    ClearRow(row[2]);
    ClearRow(row[3]);
}

int VIMatrix44D::Debug()
{
    return 0;
}

// Retail inlines the zeroing fully unrolled: the body of Zero (zero local, rotated store order) is repeated here, then the
// identity diagonal. The translation goes in the last row.
NOMOVE
void VIMatrix44D::Translate(const VIVect3D &v)
{
    double z = 0.0;
    VIVect4D *r3 = &row[3], *r1 = &row[1], *r2 = &row[2];
    row[0].y = z;
    row[0].z = z;
    row[0].w = z;
    row[0].x = z;
    r1->x = z;
    r1->y = z;
    r1->z = z;
    r1->w = z;
    r2->x = z;
    r2->y = z;
    r2->z = z;
    r2->w = z;
    r3->x = z;
    r3->y = z;
    r3->z = z;
    r3->w = z;
    row[0].x = 1.0;
    row[1].y = 1.0;
    row[2].z = 1.0;
    row[3].w = 1.0;
    row[3].x = v.x;
    row[3].y = v.y;
    row[3].z = v.z;
}

// Retail keeps all 23 stores (zeroing, the four 1.0 diagonal stores, then the three scale stores over them). Taking &row[1].y and
// &row[2].z as pointers up front stops GCC folding the overwritten stores. The uniform scale is on the diagonal, w stays 1.
NOMOVE
void VIMatrix44D::Scale(double s)
{
    double z = 0.0;
    VIVect4D *r1 = &row[1], *r2 = &row[2], *r3 = &row[3];
    row[0].y = z;
    row[0].z = z;
    row[0].w = z;
    row[0].x = z;
    r1->x = z;
    r1->y = z;
    r1->z = z;
    r1->w = z;
    r2->x = z;
    r2->y = z;
    r2->z = z;
    r2->w = z;
    r3->x = z;
    r3->y = z;
    r3->z = z;
    r3->w = z;
    double *p1 = &row[1].y, *p2 = &row[2].z;
    row[0].x = 1.0;
    *p1 = 1.0;
    *p2 = 1.0;
    row[3].w = 1.0;
    row[0].x = s;
    *p1 = s;
    *p2 = s;
}

// The per-axis scale is on the diagonal; same prologue as Scale(double).
NOMOVE
void VIMatrix44D::Scale(const VIVect3D &s)
{
    double z = 0.0;
    VIVect4D *r1 = &row[1], *r2 = &row[2], *r3 = &row[3];
    row[0].y = z;
    row[0].z = z;
    row[0].w = z;
    row[0].x = z;
    r1->x = z;
    r1->y = z;
    r1->z = z;
    r1->w = z;
    r2->x = z;
    r2->y = z;
    r2->z = z;
    r2->w = z;
    r3->x = z;
    r3->y = z;
    r3->z = z;
    r3->w = z;
    double *p1 = &row[1].y, *p2 = &row[2].z;
    row[0].x = 1.0;
    *p1 = 1.0;
    *p2 = 1.0;
    row[3].w = 1.0;
    row[0].x = s.x;
    *p1 = s.y;
    *p2 = s.z;
}

// The three axis rotations: the same zero/identity prologue as Scale, then the sin/cos terms (sin is taken before cos). The row
// pointers that retail keeps in saved registers across the trig calls (&row[2].z/&row[2].y, &row[2]/&row[2].z, &row[1]/&row[1].y)
// are hoisted above sin(); the ones it computes after cos() (row 1/3 bases, &row[1].y, &row[0].z) are declared after it.
NOMOVE
void VIMatrix44D::RotateX(double a)
{
    double *p2 = &row[2].z, *p3 = &row[2].y;
    double s = sin(a);
    double c = cos(a);
    double z = 0.0;
    VIVect4D *r1 = &row[1], *r2 = &row[2], *r3 = &row[3];
    double *p1 = &row[1].y;
    row[0].y = z;
    row[0].z = z;
    row[0].w = z;
    row[0].x = z;
    r1->x = z;
    r1->y = z;
    r1->z = z;
    r1->w = z;
    r2->x = z;
    r2->y = z;
    r2->z = z;
    r2->w = z;
    r3->x = z;
    r3->y = z;
    r3->z = z;
    r3->w = z;
    row[0].x = 1.0;
    *p1 = 1.0;
    *p2 = 1.0;
    row[3].w = 1.0;
    *p1 = c;
    row[1].z = s;
    *p3 = -s;
    *p2 = c;
}

NOMOVE
void VIMatrix44D::RotateY(double a)
{
    VIVect4D *r2 = &row[2];
    double *p2z = &row[2].z;
    double s = sin(a);
    double c = cos(a);
    double z = 0.0;
    VIVect4D *r1 = &row[1], *r3 = &row[3];
    row[0].x = z;
    row[0].y = z;
    row[0].z = z;
    row[0].w = z;
    r1->x = z;
    r1->y = z;
    r1->z = z;
    r1->w = z;
    r2->x = z;
    r2->y = z;
    r2->z = z;
    r2->w = z;
    r3->x = z;
    r3->y = z;
    r3->z = z;
    r3->w = z;
    double *p0z = &row[0].z;
    row[0].x = 1.0;
    row[1].y = 1.0;
    *p2z = 1.0;
    row[3].w = 1.0;
    row[0].x = c;
    *p0z = -s;
    r2->x = s;
    *p2z = c;
}

NOMOVE
void VIMatrix44D::RotateZ(double a)
{
    VIVect4D *r1 = &row[1];
    double *p1y = &row[1].y;
    double s = sin(a);
    double c = cos(a);
    double z = 0.0;
    VIVect4D *r2 = &row[2], *r3 = &row[3];
    row[0].x = z;
    row[0].y = z;
    row[0].z = z;
    row[0].w = z;
    r1->x = z;
    r1->y = z;
    r1->z = z;
    r1->w = z;
    r2->x = z;
    r2->y = z;
    r2->z = z;
    r2->w = z;
    r3->x = z;
    r3->y = z;
    r3->z = z;
    r3->w = z;
    row[0].x = 1.0;
    *p1y = 1.0;
    row[2].z = 1.0;
    row[3].w = 1.0;
    row[0].x = c;
    row[0].y = s;
    r1->x = -s;
    *p1y = c;
}

// Inverse of an affine matrix: the 3x3 part by its adjugate and determinant (left alone when singular), then the translation
// as minus the translation times the inverted 3x3.
NOMOVE
void VIMatrix44D::InvertAffine(const VIMatrix44D &m)
{
    double det = m.row[0][0] * m.row[1][1] * m.row[2][2] + m.row[0][1] * m.row[1][2] * m.row[2][0] + m.row[0][2] * m.row[1][0] * m.row[2][1] - m.row[0][2] * m.row[1][1] * m.row[2][0] - m.row[0][1] * m.row[1][0] * m.row[2][2] - m.row[0][0] * m.row[1][2] * m.row[2][1];
    if (det != 0.0) {
        det = 1.0 / det;
        row[0][0] = (m.row[1][1] * m.row[2][2] - m.row[1][2] * m.row[2][1]) * det;
        row[1][0] = (m.row[1][2] * m.row[2][0] - m.row[1][0] * m.row[2][2]) * det;
        row[2][0] = (m.row[1][0] * m.row[2][1] - m.row[1][1] * m.row[2][0]) * det;
        row[0][1] = (m.row[0][2] * m.row[2][1] - m.row[0][1] * m.row[2][2]) * det;
        row[1][1] = (m.row[0][0] * m.row[2][2] - m.row[0][2] * m.row[2][0]) * det;
        row[2][1] = (m.row[0][1] * m.row[2][0] - m.row[0][0] * m.row[2][1]) * det;
        row[0][2] = (m.row[0][1] * m.row[1][2] - m.row[0][2] * m.row[1][1]) * det;
        row[1][2] = (m.row[0][2] * m.row[1][0] - m.row[0][0] * m.row[1][2]) * det;
        row[2][2] = (m.row[0][0] * m.row[1][1] - m.row[0][1] * m.row[1][0]) * det;
        row[3][0] = -(row[0][0] * m.row[3][0] + row[1][0] * m.row[3][1] + row[2][0] * m.row[3][2]);
        row[3][1] = -(row[0][1] * m.row[3][0] + row[1][1] * m.row[3][1] + row[2][1] * m.row[3][2]);
        row[3][2] = -(row[0][2] * m.row[3][0] + row[1][2] * m.row[3][1] + row[2][2] * m.row[3][2]);
        row[2].w = 0.0;
        row[1].w = 0.0;
        row[0].w = 0.0;
        row[3].w = 1.0;
    }
}

// The rotation as a quaternion (double version of VIMatrix44::ConvertTo(VIQuat &)).
NOMOVE
void VIMatrix44D::ConvertTo(VIQuatD &q) const
{
    int nxt[3] = { 1, 2, 0 };
    double tr = row[0][0] + row[1][1] + row[2][2];
    double s;
    if (tr > 0.0) {
        s = sqrt(tr + 1.0);
        q.w = s * 0.5;
        s = 0.5 / s;
        q.x = (row[1][2] - row[2][1]) * s;
        q.y = (row[2][0] - row[0][2]) * s;
        q.z = (row[0][1] - row[1][0]) * s;
    } else {
        int i = 0;
        if (row[1][1] > row[0][0])
            i = 1;
        if (row[2][2] > row[i][i])
            i = 2;
        int j = nxt[i];
        int k = nxt[j];
        s = sqrt((row[i][i] - (row[j][j] + row[k][k])) + 1.0);
        q[i] = s * 0.5;
        if (s != 0.0)
            s = 0.5 / s;
        q.w = (row[j][k] - row[k][j]) * s;
        q[j] = (row[i][j] + row[j][i]) * s;
        q[k] = (row[i][k] + row[k][i]) * s;
    }
}

// The rotation as a quaternion with the scale of each axis (each row's length) and the translation.
NOMOVE
void VIMatrix44D::ConvertTo(VIQuatD &q, VIVect3D &scale, VIVect3D &t) const
{
    int nxt[3] = { 1, 2, 0 };
    VIVect3D inv;
    double s;
    int i;

    t[0] = row[3][0];
    t[1] = row[3][1];
    t[2] = row[3][2];
    inv.Set(1.0, 1.0, 1.0);
    for (i = 0; i < 3; i++) {
        scale[i] = row[i][0] * row[i][0] + row[i][1] * row[i][1] + row[i][2] * row[i][2];
        if (scale[i] > 0.0) {
            scale[i] = scale[i] * (1.0 / sqrt(scale[i]));
            inv[i] = 1.0 / scale[i];
        }
    }
    double tr = row[0][0] * inv[0] + row[1][1] * inv[1] + row[2][2] * inv[2];
    if (tr > 0.0) {
        s = sqrt(tr + 1.0);
        q.w = s * 0.5;
        s = 0.5 / s;
        q.x = (row[1][2] * inv[1] - row[2][1] * inv[2]) * s;
        q.y = (row[2][0] * inv[2] - row[0][2] * inv[0]) * s;
        q.z = (row[0][1] * inv[0] - row[1][0] * inv[1]) * s;
    } else {
        i = 0;
        if (row[1][1] > row[0][0])
            i = 1;
        if (row[2][2] > row[i][i])
            i = 2;
        int j = nxt[i];
        int k = nxt[j];
        s = sqrt((row[i][i] * inv[i] - (row[j][j] * inv[j] + row[k][k] * inv[k])) + 1.0);
        q[i] = s * 0.5;
        if (s != 0.0)
            s = 0.5 / s;
        q.w = (row[j][k] * inv[j] - row[k][j] * inv[k]) * s;
        q[j] = (row[i][j] * inv[i] + row[j][i] * inv[j]) * s;
        q[k] = (row[i][k] * inv[i] + row[k][i] * inv[k]) * s;
    }
}

// The rotation as a quaternion with the uniform scale (row 0's length) and the translation.
NOMOVE
void VIMatrix44D::ConvertTo(VIQuatD &q, double &scale, VIVect3D &t) const
{
    int nxt[3] = { 1, 2, 0 };
    double inv = 1.0;
    double s;

    t[0] = row[3][0];
    t[1] = row[3][1];
    t[2] = row[3][2];
    scale = row[0][0] * row[0][0] + row[0][1] * row[0][1] + row[0][2] * row[0][2];
    if (scale > 0.0) {
        scale = scale * (1.0 / sqrt(scale));
        inv = 1.0 / scale;
    }
    double tr = (row[0][0] + row[1][1] + row[2][2]) * inv;
    if (tr > 0.0) {
        s = sqrt(tr + 1.0);
        q.w = s * 0.5;
        s = 0.5 / s;
        q.x = (row[1][2] - row[2][1]) * s * inv;
        q.y = (row[2][0] - row[0][2]) * s * inv;
        q.z = (row[0][1] - row[1][0]) * s * inv;
    } else {
        int i = 0;
        if (row[1][1] > row[0][0])
            i = 1;
        if (row[2][2] > row[i][i])
            i = 2;
        int j = nxt[i];
        int k = nxt[j];
        s = sqrt((row[i][i] - (row[j][j] + row[k][k])) * inv + 1.0);
        q[i] = s * 0.5;
        if (s != 0.0)
            s = 0.5 / s;
        q.w = (row[j][k] - row[k][j]) * s * inv;
        q[j] = (row[i][j] + row[j][i]) * s * inv;
        q[k] = (row[i][k] + row[k][i]) * s * inv;
    }
}

// Euler angles, Z then X then Y (the same arrangement as VIMatrix44::ConvertToEulerZXY, in doubles). Hoisting &row[2].z/&row[2].x
// reproduces retail's two saved pointer registers.
// Draft, 45/85 aligned (0x108 vs 0x154): retail leaves a nop after every soft-float call and keeps the results in other registers.
NOMOVE
void VIMatrix44D::ConvertToEulerZXY(VIVect3D &e) const
{
    const double *p2z = &row[2].z, *p2x = &row[2].x;
    double cx = sqrt(*p2z * *p2z + *p2x * *p2x);
    if (cx > 0.0) {
        e.z = atan2(row[0].y, row[1].y);
        e.y = atan2(-row[2].y, cx);
        e.x = atan2(*p2x, *p2z);
    } else {
        e.z = atan2(-row[1].x, row[0].x);
        e.y = atan2(-row[2].y, cx);
        e.x = 0.0;
    }
}

// Euler angles, X then Y then Z (the double version of VIMatrix44::ConvertToEulerXYZ); &row[0].y is hoisted into a saved register.
NOMOVE
void VIMatrix44D::ConvertToEulerXYZ(VIVect3D &e) const
{
    const double *p0y = &row[0].y;
    double cy = sqrt(row[0].x * row[0].x + *p0y * *p0y);
    if (cy > 0.0) {
        e.z = atan2(row[1].z, row[2].z);
        e.y = atan2(-row[0].z, cy);
        e.x = atan2(*p0y, row[0].x);
    } else {
        e.z = atan2(-row[2].y, row[1].y);
        e.y = atan2(-row[0].z, cy);
        e.x = 0.0;
    }
}

// v transformed as a direction: without the translation.
NOMOVE
void VIMatrix44D::SubMatrixMul(const VIVect3D &v, VIVect3D &out) const
{
    out[0] = row[0][0] * v[0];
    out[1] = row[0][1] * v[0];
    out[2] = row[0][2] * v[0];
    out[0] += row[1][0] * v[1];
    out[1] += row[1][1] * v[1];
    out[2] += row[1][2] * v[1];
    out[0] += row[2][0] * v[2];
    out[1] += row[2][1] * v[2];
    out[2] += row[2][2] * v[2];
}

// The same, scaled by w and added to the output.
NOMOVE
void VIMatrix44D::SubMatrixBlendAccum(const VIVect3D &v, double f, VIVect3D &out) const
{
    out[0] += row[0][0] * v[0] * f;
    out[1] += row[0][1] * v[0] * f;
    out[2] += row[0][2] * v[0] * f;
    out[0] += row[1][0] * v[1] * f;
    out[1] += row[1][1] * v[1] * f;
    out[2] += row[1][2] * v[1] * f;
    out[0] += row[2][0] * v[2] * f;
    out[1] += row[2][1] * v[2] * f;
    out[2] += row[2][2] * v[2] * f;
}

// (x, y, z, 1) times matrix
NOMOVE
VIVect4D operator*(const VIVect3D &v, const VIMatrix44D &m)
{
    VIVect4D result;
    ScaleRow(result, m.row[0], v[0]);
    AddScaledRow(result, m.row[1], v[1]);
    AddScaledRow(result, m.row[2], v[2]);
    AddScaledRow(result, m.row[3], 1.0);
    return result;
}

// Heading round y, pitch round x, roll round z.
NOMOVE
void VIMatrix44D::RotateHPR(const VIVect3D &hpr)
{
    double sh = sin(hpr[0]), ch = cos(hpr[0]);
    double sp = sin(hpr[1]), cp = cos(hpr[1]);
    double sr = sin(hpr[2]), cr = cos(hpr[2]);

    row[0][0] = cr * ch + sr * sp * sh;  row[0][1] = sr * cp; row[0][2] = -cr * sh + sr * sp * ch; row[0][3] = 0.0;
    row[1][0] = -sr * ch + cr * sp * sh; row[1][1] = cr * cp; row[1][2] = sr * sh + cr * sp * ch;  row[1][3] = 0.0;
    row[2][0] = cp * sh;              row[2][1] = -sp;     row[2][2] = cp * ch;              row[2][3] = 0.0;
    row[3][0] = 0.0;                 row[3][1] = 0.0;    row[3][2] = 0.0;                 row[3][3] = 1.0;
}

// row vector times matrix
NOMOVE
VIVect4D operator*(const VIVect4D &v, const VIMatrix44D &m)
{
    VIVect4D result;
    ScaleRow(result, m.row[0], v[0]);
    AddScaledRow(result, m.row[1], v[1]);
    AddScaledRow(result, m.row[2], v[2]);
    AddScaledRow(result, m.row[3], v[3]);
    return result;
}

// Element-wise matrix op scalar: row pointers taken up front reproduce retail's saved-register bases.
NOMOVE
void VIMatrix44D::Add(const VIMatrix44D &m, double s)
{
    const VIVect4D *a1 = &m.row[1], *a2 = &m.row[2], *a3 = &m.row[3];
    VIVect4D *r1 = &row[1], *r2 = &row[2], *r3 = &row[3];
    row[0].x = m.row[0].x + s;
    row[0].y = m.row[0].y + s;
    row[0].z = m.row[0].z + s;
    row[0].w = m.row[0].w + s;
    r1->x = a1->x + s;
    r1->y = a1->y + s;
    r1->z = a1->z + s;
    r1->w = a1->w + s;
    r2->x = a2->x + s;
    r2->y = a2->y + s;
    r2->z = a2->z + s;
    r2->w = a2->w + s;
    r3->x = a3->x + s;
    r3->y = a3->y + s;
    r3->z = a3->z + s;
    r3->w = a3->w + s;
}

// The matrix sum: row pointers taken up front (destination first, for the spill-slot order) reproduce retail's hoisted bases.
NOMOVE
void VIMatrix44D::Add(const VIMatrix44D &a, const VIMatrix44D &b)
{
    VIVect4D *r1 = &row[1], *r2 = &row[2], *r3 = &row[3];
    const VIVect4D *a1 = &a.row[1], *a2 = &a.row[2], *a3 = &a.row[3];
    const VIVect4D *b1 = &b.row[1], *b2 = &b.row[2], *b3 = &b.row[3];
    row[0].x = a.row[0].x + b.row[0].x;
    row[0].y = a.row[0].y + b.row[0].y;
    row[0].z = a.row[0].z + b.row[0].z;
    row[0].w = a.row[0].w + b.row[0].w;
    r1->x = a1->x + b1->x;
    r1->y = a1->y + b1->y;
    r1->z = a1->z + b1->z;
    r1->w = a1->w + b1->w;
    r2->x = a2->x + b2->x;
    r2->y = a2->y + b2->y;
    r2->z = a2->z + b2->z;
    r2->w = a2->w + b2->w;
    r3->x = a3->x + b3->x;
    r3->y = a3->y + b3->y;
    r3->z = a3->z + b3->z;
    r3->w = a3->w + b3->w;
}

NOMOVE
void VIMatrix44D::Mul(const VIMatrix44D &m, double s)
{
    const VIVect4D *a1 = &m.row[1], *a2 = &m.row[2], *a3 = &m.row[3];
    VIVect4D *r1 = &row[1], *r2 = &row[2], *r3 = &row[3];
    row[0].x = m.row[0].x * s;
    row[0].y = m.row[0].y * s;
    row[0].z = m.row[0].z * s;
    row[0].w = m.row[0].w * s;
    r1->x = a1->x * s;
    r1->y = a1->y * s;
    r1->z = a1->z * s;
    r1->w = a1->w * s;
    r2->x = a2->x * s;
    r2->y = a2->y * s;
    r2->z = a2->z * s;
    r2->w = a2->w * s;
    r3->x = a3->x * s;
    r3->y = a3->y * s;
    r3->z = a3->z * s;
    r3->w = a3->w * s;
}

NOMOVE
void VIMatrix44D::Mul(const VIMatrix44D &a, const VIMatrix44D &b)
{
    ScaleRow(row[0], b.row[0], a.row[0].x);
    AddScaledRow(row[0], b.row[1], a.row[0].y);
    AddScaledRow(row[0], b.row[2], a.row[0].z);
    AddScaledRow(row[0], b.row[3], a.row[0].w);
    ScaleRow(row[1], b.row[0], a.row[1].x);
    AddScaledRow(row[1], b.row[1], a.row[1].y);
    AddScaledRow(row[1], b.row[2], a.row[1].z);
    AddScaledRow(row[1], b.row[3], a.row[1].w);
    ScaleRow(row[2], b.row[0], a.row[2].x);
    AddScaledRow(row[2], b.row[1], a.row[2].y);
    AddScaledRow(row[2], b.row[2], a.row[2].z);
    AddScaledRow(row[2], b.row[3], a.row[2].w);
    ScaleRow(row[3], b.row[0], a.row[3].x);
    AddScaledRow(row[3], b.row[1], a.row[3].y);
    AddScaledRow(row[3], b.row[2], a.row[3].z);
    AddScaledRow(row[3], b.row[3], a.row[3].w);
}

// v times this matrix, in out.
NOMOVE
void VIMatrix44D::Mul(const VIVect4D &v, VIVect4D &out) const
{
    ScaleRow(out, row[0], v[0]);
    AddScaledRow(out, row[1], v[1]);
    AddScaledRow(out, row[2], v[2]);
    AddScaledRow(out, row[3], v[3]);
}

// The point (v, 1) times this matrix, in out.
NOMOVE
void VIMatrix44D::Mul(const VIVect3D &v, VIVect4D &out) const
{
    ScaleRow(out, row[0], v[0]);
    AddScaledRow(out, row[1], v[1]);
    AddScaledRow(out, row[2], v[2]);
    AddScaledRow(out, row[3], 1.0);
}

NOMOVE
void VIMatrix44D::BlendAccum(const VIVect4D &v, double w, VIVect4D &out) const
{
    const VIVect4D *r1 = &row[1], *r2 = &row[2], *r3 = &row[3];
    double a = v.x * w;
    out.x = out.x + row[0].x * a;
    out.y = out.y + row[0].y * a;
    out.z = out.z + row[0].z * a;
    out.w = out.w + row[0].w * a;
    a = v.y * w;
    out.x = out.x + r1->x * a;
    out.y = out.y + r1->y * a;
    out.z = out.z + r1->z * a;
    out.w = out.w + r1->w * a;
    a = v.z * w;
    out.x = out.x + r2->x * a;
    out.y = out.y + r2->y * a;
    out.z = out.z + r2->z * a;
    out.w = out.w + r2->w * a;
    a = v.w * w;
    out.x = out.x + r3->x * a;
    out.y = out.y + r3->y * a;
    out.z = out.z + r3->z * a;
    out.w = out.w + r3->w * a;
}

// The point (v, 1), scaled by w and added to the output.
NOMOVE
void VIMatrix44D::BlendAccum(const VIVect3D &v, double w, VIVect4D &out) const
{
    AddScaledRow(out, row[0], v[0] * w);
    AddScaledRow(out, row[1], v[1] * w);
    AddScaledRow(out, row[2], v[2] * w);
    AddScaledRow(out, row[3], w);
}

NOMOVE
void VIMatrix44D::Rotate(const VIQuatD &q)
{
    double s = 2.0 / (q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z);
    double xs = q.x * s, ys = q.y * s, zs = q.z * s;
    double wx = q.w * xs, wy = q.w * ys, wz = q.w * zs;
    double xx = q.x * xs, xy = q.x * ys, xz = q.x * zs;
    double yy = q.y * ys, yz = q.y * zs, zz = q.z * zs;
    double *r01 = &row[0].y, *r02 = &row[0].z, *r10 = &row[1].x, *r11 = &row[1].y;
    double *r12 = &row[1].z, *r20 = &row[2].x, *r21 = &row[2].y, *r22 = &row[2].z;

    row[0].x = 1.0 - (yy + zz);
    *r01 = xy + wz;
    *r02 = xz - wy;
    row[0].w = 0.0;
    *r10 = xy - wz;
    *r11 = 1.0 - (xx + zz);
    *r12 = yz + wx;
    row[1].w = 0.0;
    *r20 = xz + wy;
    *r21 = yz - wx;
    *r22 = 1.0 - (xx + yy);
    row[2].w = 0.0;
    row[3].x = 0.0;
    row[3].y = 0.0;
    row[3].z = 0.0;
    row[3].w = 1.0;
}

// The same rotation with a scale and a translation.
NOMOVE
void VIMatrix44D::Transform(const VIVect3D &hpr, double s, const VIVect3D &t)
{
    double sh = sin(hpr[0]), ch = cos(hpr[0]);
    double sp = sin(hpr[1]), cp = cos(hpr[1]);
    double sr = sin(hpr[2]), cr = cos(hpr[2]);

    row[0][0] = (cr * ch + sr * sp * sh) * s;  row[0][1] = sr * cp * s; row[0][2] = (-cr * sh + sr * sp * ch) * s; row[0][3] = 0.0;
    row[1][0] = (-sr * ch + cr * sp * sh) * s; row[1][1] = cr * cp * s; row[1][2] = (sr * sh + cr * sp * ch) * s;  row[1][3] = 0.0;
    row[2][0] = cp * sh * s;                row[2][1] = -sp * s;     row[2][2] = cp * ch * s;                row[2][3] = 0.0;
    row[3][0] = t[0];                       row[3][1] = t[1];        row[3][2] = t[2];                       row[3][3] = 1.0;
}

// The same with a scale for each axis.
NOMOVE
void VIMatrix44D::Transform(const VIVect3D &hpr, const VIVect3D &s, const VIVect3D &t)
{
    double sh = sin(hpr[0]), ch = cos(hpr[0]);
    double sp = sin(hpr[1]), cp = cos(hpr[1]);
    double sr = sin(hpr[2]), cr = cos(hpr[2]);

    row[0][0] = (cr * ch + sr * sp * sh) * s[0];  row[0][1] = sr * cp * s[0]; row[0][2] = (-cr * sh + sr * sp * ch) * s[0]; row[0][3] = 0.0;
    row[1][0] = (-sr * ch + cr * sp * sh) * s[1]; row[1][1] = cr * cp * s[1]; row[1][2] = (sr * sh + cr * sp * ch) * s[1];  row[1][3] = 0.0;
    row[2][0] = cp * sh * s[2];                row[2][1] = -sp * s[2];     row[2][2] = cp * ch * s[2];                row[2][3] = 0.0;
    row[3][0] = t[0];                       row[3][1] = t[1];        row[3][2] = t[2];                       row[3][3] = 1.0;
}

// The rotation of a unit quaternion with a scale and a translation.
NOMOVE
void VIMatrix44D::Transform(const VIQuatD &q, double s, const VIVect3D &t)
{
    double w2 = q.w + q.w;
    double wx = w2 * q.x, wy = w2 * q.y, wz = w2 * q.z;
    double x2 = q.x + q.x;
    double xx = x2 * q.x, xy = x2 * q.y, xz = x2 * q.z;
    double y2 = q.y + q.y;
    double yy = y2 * q.y, yz = y2 * q.z;
    double zz = (q.z + q.z) * q.z;

    row[0][0] = (1.0 - (yy + zz)) * s; row[0][1] = (xy + wz) * s;         row[0][2] = (xz - wy) * s;         row[0][3] = 0.0;
    row[1][0] = (xy - wz) * s;         row[1][1] = (1.0 - (xx + zz)) * s; row[1][2] = (yz + wx) * s;         row[1][3] = 0.0;
    row[2][0] = (xz + wy) * s;         row[2][1] = (yz - wx) * s;         row[2][2] = (1.0 - (xx + yy)) * s; row[2][3] = 0.0;
    row[3][0] = t[0];                  row[3][1] = t[1];                  row[3][2] = t[2];                  row[3][3] = 1.0;
}

// The same with a scale for each axis.
NOMOVE
void VIMatrix44D::Transform(const VIQuatD &q, const VIVect3D &s, const VIVect3D &t)
{
    double w2 = q.w + q.w;
    double wx = w2 * q.x, wy = w2 * q.y, wz = w2 * q.z;
    double x2 = q.x + q.x;
    double xx = x2 * q.x, xy = x2 * q.y, xz = x2 * q.z;
    double y2 = q.y + q.y;
    double yy = y2 * q.y, yz = y2 * q.z;
    double zz = (q.z + q.z) * q.z;

    row[0][0] = (1.0 - (yy + zz)) * s[0]; row[0][1] = (xy + wz) * s[0];         row[0][2] = (xz - wy) * s[0];         row[0][3] = 0.0;
    row[1][0] = (xy - wz) * s[1];         row[1][1] = (1.0 - (xx + zz)) * s[1]; row[1][2] = (yz + wx) * s[1];         row[1][3] = 0.0;
    row[2][0] = (xz + wy) * s[2];         row[2][1] = (yz - wx) * s[2];         row[2][2] = (1.0 - (xx + yy)) * s[2]; row[2][3] = 0.0;
    row[3][0] = t[0];                  row[3][1] = t[1];                  row[3][2] = t[2];                  row[3][3] = 1.0;
}

NOMOVE
void VIMatrix44D::UnitRotate(const VIQuatD &q)
{
    double w2 = q.w + q.w;
    double wx = w2 * q.x, wy = w2 * q.y, wz = w2 * q.z;
    double *r01 = &row[0].y, *r02 = &row[0].z, *r10 = &row[1].x, *r11 = &row[1].y;
    double *r12 = &row[1].z, *r20 = &row[2].x, *r21 = &row[2].y, *r22 = &row[2].z;
    double x2 = q.x + q.x;
    double xx = x2 * q.x, xy = x2 * q.y, xz = x2 * q.z;
    double y2 = q.y + q.y;
    double yy = y2 * q.y, yz = y2 * q.z;
    double zz = (q.z + q.z) * q.z;

    row[0].x = 1.0 - (yy + zz);
    *r01 = xy + wz;
    *r02 = xz - wy;
    row[0].w = 0.0;
    *r10 = xy - wz;
    *r11 = 1.0 - (xx + zz);
    *r12 = yz + wx;
    row[1].w = 0.0;
    *r20 = xz + wy;
    *r21 = yz - wx;
    *r22 = 1.0 - (xx + yy);
    row[2].w = 0.0;
    row[3].x = 0.0;
    row[3].y = 0.0;
    row[3].z = 0.0;
    row[3].w = 1.0;
}
