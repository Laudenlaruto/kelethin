// srs/VIMatrix33: the 3x3 matrix (2-D transform, the translation is row 2).
#define VIVECT3_COPY
#include "vimath.h"

int VIMatrix33::Debug()
{
    return 0;
}

VIMatrix33::~VIMatrix33()
{
}

static inline void ZeroRow(VIVect3 &d)
{
    d.x = 0.0f;
    d.y = 0.0f;
    d.z = 0.0f;
}

void VIMatrix33::Identity()
{
    Zero();
    row[0].x = 1.0f;
    row[1].y = 1.0f;
    row[2].z = 1.0f;
}

static inline void MulRow(VIVect3 &d, const VIVect3 &s, float f)
{
    d.x = s.x * f;
    d.y = s.y * f;
    d.z = s.z * f;
}

void VIMatrix33::Mul(const VIMatrix33 &a, float f)
{
    MulRow(row[0], a.row[0], f);
    MulRow(row[1], a.row[1], f);
    MulRow(row[2], a.row[2], f);
}

static inline void AddRow(VIVect3 &d, const VIVect3 &s, float f)
{
    d.x = s.x + f;
    d.y = s.y + f;
    d.z = s.z + f;
}

static inline void AddRow(VIVect3 &d, const VIVect3 &a, const VIVect3 &b)
{
    d.x = a.x + b.x;
    d.y = a.y + b.y;
    d.z = a.z + b.z;
}

void VIMatrix33::Add(const VIMatrix33 &a, float f)
{
    AddRow(row[0], a.row[0], f);
    AddRow(row[1], a.row[1], f);
    AddRow(row[2], a.row[2], f);
}

void VIMatrix33::Add(const VIMatrix33 &a, const VIMatrix33 &b)
{
    AddRow(row[0], a.row[0], b.row[0]);
    AddRow(row[1], a.row[1], b.row[1]);
    AddRow(row[2], a.row[2], b.row[2]);
}

// d = a.row[i] * b, one row. Retail hoists b+12/b+24 then d+12/d+24 up front and reads a's coefficients at constant offsets
// from a1: passing a and a constant row index (not the row as a reference) keeps a's rows from being hoisted.
static inline void MulRowMat(VIVect3 &d, const VIMatrix33 &a, int i, const VIVect3 &b0, const VIVect3 &b1, const VIVect3 &b2)
{
    float c0 = a.row[i].x;
    d.x = b0.x * c0;
    d.y = b0.y * c0;
    d.z = b0.z * c0;
    float c1 = a.row[i].y;
    d.x += b1.x * c1;
    d.y += b1.y * c1;
    d.z += b1.z * c1;
    float c2 = a.row[i].z;
    d.x += b2.x * c2;
    d.y += b2.y * c2;
    d.z += b2.z * c2;
}

void VIMatrix33::Mul(const VIMatrix33 &a, const VIMatrix33 &b)
{
    const VIVect3 *b1 = &b.row[1], *b2 = &b.row[2];
    VIVect3 *d1 = &row[1], *d2 = &row[2];
    MulRowMat(row[0], a, 0, b.row[0], *b1, *b2);
    MulRowMat(*d1, a, 1, b.row[0], *b1, *b2);
    MulRowMat(*d2, a, 2, b.row[0], *b1, *b2);
}

VIMatrix33::VIMatrix33()
{
    Zero();
}

VIMatrix33::VIMatrix33(const VIMatrix33 &m)
{
    row[0] = m.row[0];
    row[1] = m.row[1];
    row[2] = m.row[2];
}

VIMatrix33 &VIMatrix33::operator=(const VIMatrix33 &m)
{
    row[0] = m.row[0];
    row[1] = m.row[1];
    row[2] = m.row[2];
    return *this;
}

// Gauss and Jordan with a choice of the row: a becomes the identity and this the inverse. -1 when there is none.
// Before SwapRows(): retail does not expand it here.
int VIMatrix33::Invert(const VIMatrix33 &m)
{
    VIMatrix33 a(m);
    int i, j;
    float share;
    ZeroRow(row[0]);
    ZeroRow(row[1]);
    ZeroRow(row[2]);
    row[0].x = 1.0f;
    row[1].y = 1.0f;
    row[2].z = 1.0f;
    for (i = 0; i < 3; i++) {
        float pivot = a.row[i][i];
        float largest = __builtin_fabsf(pivot);
        int best = i;
        for (j = i + 1; j < 3; j++) {
            if (__builtin_fabsf(a.row[j][i]) > largest) {
                largest = __builtin_fabsf(a.row[j][i]);
                pivot = a.row[j][i];
                best = j;
            }
        }
        if (pivot == 0.0f)
            return -1;
        a.SwapRows(i, best);
        SwapRows(i, best);
        share = 1.0f / pivot;
        a.row[i] *= share;
        row[i] *= share;
        for (j = 0; j < 3; j++) {
            if (j != i) {
                share = -a.row[j][i];
                a.row[j].AddScaled(a.row[i], share);
                row[j].AddScaled(row[i], share);
            }
        }
    }
    return 0;
}

void VIMatrix33::Zero()
{
    ZeroRow(row[0]);
    ZeroRow(row[1]);
    ZeroRow(row[2]);
}

// Swaps two rows through a VIVect3 temporary (the temporary is what reserves retail's 16 bytes of stack).
void VIMatrix33::SwapRows(int i, int j)
{
    VIVect3 t;
    t = row[i];
    row[i] = row[j];
    row[j] = t;
}

// Indexed through VIVect3::operator[]: that spelling keeps retail's extra induction variables (a flat float cast folds them).
void VIMatrix33::Transpose()
{
    for (int i = 0; i < 3; i++)
        for (int j = i; j < 3; j++) {
            float t = row[i][j];
            row[i][j] = row[j][i];
            row[j][i] = t;
        }
}

void VIMatrix33::Transpose(const VIMatrix33 &m)
{
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            row[j][i] = m.row[i][j];
        }
    }
}

void VIMatrix33::Store(float *p) const
{
    for (int i = 0; i < 3; i++) {
        *p++ = row[i].x;
        *p++ = row[i].y;
        *p++ = row[i].z;
    }
}

// row vector times matrix
VIVect3 operator*(const VIVect3 &v, const VIMatrix33 &m)
{
    VIVect3 result = m.row[0] * v.x;
    result.AddScaled(m.row[1], v.y);
    result.AddScaled(m.row[2], v.z);
    return result;
}

// (x, y, 1) times matrix
VIVect3 operator*(const VIVect2 &v, const VIMatrix33 &m)
{
    VIVect3 result = m.row[0] * v.x;
    result.AddScaled(m.row[1], v.y);
    result += m.row[2];
    return result;
}

// The translation is stored after the three rows (floats 9 and 10 of the object), not in row 2.
void VIMatrix33::Translate(const VIVect2 &v)
{
    ZeroRow(row[0]);
    ZeroRow(row[1]);
    ZeroRow(row[2]);
    row[0].x = 1.0f;
    row[1].y = 1.0f;
    row[2].z = 1.0f;
    (&row[0].x)[9] = v.x;
    (&row[0].x)[10] = v.y;
}

void VIMatrix33::Scale(float s)
{
    ZeroRow(row[0]);
    ZeroRow(row[1]);
    ZeroRow(row[2]);
    float *p = &row[1].y;
    row[0].x = 1.0f;
    *p = 1.0f;
    row[2].z = 1.0f;
    row[0].x = s;
    *p = s;
}

void VIMatrix33::Rotate(float a)
{
    float s = sinf(a);
    float c = cosf(a);
    ZeroRow(row[0]);
    ZeroRow(row[1]);
    ZeroRow(row[2]);
    float *p = &row[1].y;
    row[0].x = 1.0f;
    *p = 1.0f;
    row[0].y = s;
    row[2].z = 1.0f;
    row[0].x = c;
    row[1].x = -s;
    *p = c;
}

void VIMatrix33::Transform(float a, float s, const VIVect2 &v)
{
    float sn = sinf(a);
    float cs = cosf(a);
    row[0].y = sn * s;
    row[0].x = cs * s;
    row[1].y = cs * s;
    row[1].x = -sn * s;
    row[2].x = v.x;
    row[2].y = v.y;
}

void VIMatrix33::Transform(float a, const VIVect2 &s, const VIVect2 &v)
{
    float sn = sinf(a);
    float cs = cosf(a);
    row[0].x = cs * s[0];
    row[0][1] = sn * s[1];
    row[1].x = -sn * s[0];
    row[1].y = cs * s[1];
    row[2].x = v[0];
    row[2].y = v[1];
}

void VIMatrix33::Scale(const VIVect2 &v)
{
    ZeroRow(row[0]);
    ZeroRow(row[1]);
    ZeroRow(row[2]);
    float *p = &row[1].y;
    row[0].x = 1.0f;
    *p = 1.0f;
    row[2].z = 1.0f;
    row[0].x = v.x;
    *p = v.y;
}
