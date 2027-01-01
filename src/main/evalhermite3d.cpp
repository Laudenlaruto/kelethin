// Unit main/evalHermite3D: matrix, quaternion and plane math.
#include "math3d.h"
#include "creature.h"       // Point2
#include "light.h"          // Box
#include "body.h"           // Quat
#include "vec.h"

extern "C" float atan2f(float y, float x);

float distanceToPlane(Point3 *a, Point3 *b, Point3 *c)
{
    float f0 = c->x - a->x;
    float f1 = b->x;
    float f2 = c->y - a->y;
    float f3 = b->y;
    float f4 = c->z - a->z;
    float f5 = b->z;

    return (f1 * f0) + (f3 * f2) + (f5 * f4);
}

void matConvertToGL(float *out, Matrix33 *m, Point3 *p)
{
    out[0] = m->m[0];
    out[4] = m->m[1];
    out[8] = m->m[2];
    out[12] = p->x;
    out[1] = m->m[3];
    out[5] = m->m[4];
    out[9] = m->m[5];
    out[13] = p->y;
    out[2] = m->m[6];
    out[6] = m->m[7];
    out[10] = m->m[8];
    out[14] = p->z;
    out[3] = 0.0f;
    out[7] = 0.0f;
    out[11] = 0.0f;
    out[15] = 1.0f;
}

// Cubic Hermite basis: t in [0, 1], end points p0/p1 and tangents m0/m1.
float evalHermite(float t, float p0, float p1, float m0, float m1)
{
    float t2 = t * t;
    float t3 = t2 * t;
    float t23 = t2 * 3.0f;
    return (2.0f * t3 - t23) * p0 + p0 + (t3 * -2.0f + t23) * p1 + (t3 - 2.0f * t2 + t) * m0 + (t3 - t2) * m1;
}

// out = a * b (row vectors times columns; the result is built aside so that out may be a or b).
Matrix33 *matMul(Matrix33 *out, Matrix33 *a, Matrix33 *b)
{
    Matrix33 r;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++)
            r.m[i * 3 + j] = a->m[i * 3] * b->m[j] + a->m[i * 3 + 1] * b->m[j + 3] + a->m[i * 3 + 2] * b->m[j + 6];
    }
    *out = r;
    return out;
}

Matrix33 *matTranspose(Matrix33 *out, Matrix33 *m)
{
    Matrix33 r;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++)
            r.m[i * 3 + j] = m->m[j * 3 + i];
    }
    *out = r;
    return out;
}

// The vector is copied first, so that out may alias it.
Point3 *matUntransform(Point3 *out, Matrix33 *m, Point3 *in)
{
    Point3 t = *in;
    out->x = m->m[0] * t.x + m->m[1] * t.y + m->m[2] * t.z;
    out->y = m->m[3] * t.x + m->m[4] * t.y + m->m[5] * t.z;
    out->z = m->m[6] * t.x + m->m[7] * t.y + m->m[8] * t.z;
    return out;
}

Point3 *matTransform(Point3 *out, Matrix33 *m, Point3 *in)
{
    Point3 t = *in;
    out->x = m->m[0] * t.x + m->m[3] * t.y + m->m[6] * t.z;
    out->y = m->m[1] * t.x + m->m[4] * t.y + m->m[7] * t.z;
    out->z = m->m[2] * t.x + m->m[5] * t.y + m->m[8] * t.z;
    return out;
}

static inline void transformPoint(Point3 *out, Matrix34 *m, Point3 *in)
{
    Point3 t = *in;
    out->x = m->m[0] * t.x + m->m[3] * t.y + m->m[6] * t.z + m->m[9];
    out->y = m->m[1] * t.x + m->m[4] * t.y + m->m[7] * t.z + m->m[10];
    out->z = m->m[2] * t.x + m->m[5] * t.y + m->m[8] * t.z + m->m[11];
}

Point3 *matTransform(Point3 *out, Matrix34 *m, Point3 *in)
{
    transformPoint(out, m, in);
    return out;
}

Point3 *matTransform34Vec(Point3 *out, Matrix34 *m, Point3 *in)
{
    Point3 t = *in;
    out->x = m->m[0] * t.x + m->m[3] * t.y + m->m[6] * t.z;
    out->y = m->m[1] * t.x + m->m[4] * t.y + m->m[7] * t.z;
    out->z = m->m[2] * t.x + m->m[5] * t.y + m->m[8] * t.z;
    return out;
}

Point3 *matUntransform34Vec(Point3 *out, Matrix34 *m, Point3 *in)
{
    Point3 t = *in;
    out->x = m->m[0] * t.x + m->m[1] * t.y + m->m[2] * t.z;
    out->y = m->m[3] * t.x + m->m[4] * t.y + m->m[5] * t.z;
    out->z = m->m[6] * t.x + m->m[7] * t.y + m->m[8] * t.z;
    return out;
}

// Moves the matrix's translation by (x, y, z) taken in its own rotated frame.
void matTrans(Matrix34 *a, float x, float y, float z)
{
    a->m[9] += a->m[0] * x + a->m[3] * y + a->m[6] * z;
    a->m[10] += a->m[1] * x + a->m[4] * y + a->m[7] * z;
    a->m[11] += a->m[2] * x + a->m[5] * y + a->m[8] * z;
}

void matTrans(Matrix44 *a, float x, float y, float z)
{
    a->m[12] += a->m[0] * x + a->m[4] * y + a->m[8] * z;
    a->m[13] += a->m[1] * x + a->m[5] * y + a->m[9] * z;
    a->m[14] += a->m[2] * x + a->m[6] * y + a->m[10] * z;
    a->m[15] += a->m[3] * x + a->m[7] * y + a->m[11] * z;
}

Matrix44 *matMul(Matrix44 *out, Matrix44 *a, Matrix44 *b)
{
    Matrix44 r;
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++)
            r.m[i * 4 + j] = a->m[i * 4] * b->m[j] + a->m[i * 4 + 1] * b->m[j + 4] + a->m[i * 4 + 2] * b->m[j + 8] +
                             a->m[i * 4 + 3] * b->m[j + 12];
    }
    *out = r;
    return out;
}

// The translation row of a is carried through b as well.
Matrix34 *matMul(Matrix34 *out, Matrix34 *a, Matrix34 *b)
{
    Matrix34 r;
    int i, j;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++)
            r.m[i * 3 + j] = a->m[i * 3] * b->m[j] + a->m[i * 3 + 1] * b->m[j + 3] + a->m[i * 3 + 2] * b->m[j + 6];
    }
    for (j = 0; j < 3; j++)
        r.m[i * 3 + j] = a->m[i * 3] * b->m[j] + a->m[i * 3 + 1] * b->m[j + 3] + a->m[i * 3 + 2] * b->m[j + 6] +
                         b->m[j + 9];
    *out = r;
    return out;
}

// Rotates b by the 3x3 matrix a; the translation of b is carried over.
Matrix34 *matMul(Matrix34 *out, Matrix33 *a, Matrix34 *b)
{
    Matrix34 r;
    int i, j;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++)
            r.m[i * 3 + j] = a->m[i * 3] * b->m[j] + a->m[i * 3 + 1] * b->m[j + 3] + a->m[i * 3 + 2] * b->m[j + 6];
    }
    for (j = 0; j < 3; j++)
        r.m[i * 3 + j] = b->m[j + 9];
    *out = r;
    return out;
}

// a is a 3x3 rotation with its translation as the fourth row; b is a full 4x4 matrix.
Matrix44 *matMul(Matrix44 *out, Matrix34 *a, Matrix44 *b)
{
    Matrix44 r;
    int i, j;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 4; j++)
            r.m[i * 4 + j] = a->m[i * 3] * b->m[j] + a->m[i * 3 + 1] * b->m[j + 4] + a->m[i * 3 + 2] * b->m[j + 8];
    }
    for (j = 0; j < 4; j++)
        r.m[i * 4 + j] = a->m[i * 3] * b->m[j] + a->m[i * 3 + 1] * b->m[j + 4] + a->m[i * 3 + 2] * b->m[j + 8] +
                         b->m[j + 12];
    *out = r;
    return out;
}

// Perspective projection: x and y scaled by `scale` times their half sizes, depth mapped between the near and far
// distances (d0..d1 is the depth range the output is mapped to).
void matMakeViewMatrix(Matrix44 *m, float sx, float sy, float scale, float d0, float d1, float nearZ, float farZ)
{
    float a = (d1 - d0) * farZ;
    float w = a * nearZ / (farZ - nearZ);
    float z = d1 - a / (farZ - nearZ);
    m->m[0] = scale * sx;
    m->m[1] = 0.0f;
    m->m[2] = 0.0f;
    m->m[3] = 0.0f;
    m->m[4] = 0.0f;
    m->m[5] = scale * sy;
    m->m[6] = 0.0f;
    m->m[7] = 0.0f;
    m->m[8] = 0.0f;
    m->m[9] = 0.0f;
    m->m[10] = z;
    m->m[11] = 1.0f;
    m->m[12] = 0.0f;
    m->m[13] = 0.0f;
    m->m[14] = w;
    m->m[15] = 0.0f;
}

// The same projection as matMakeViewMatrix with the depth terms scaled by 16 and 2^46 (the character and world
// passes keep their depth in that range).
void matMakeCharViewMatrix(Matrix44 *m, float sx, float sy, float scale, float d0, float d1, float nearZ, float farZ)
{
    float a = (d1 - d0) * farZ;
    float w = a * nearZ / (farZ - nearZ);
    float z = d1 - a / (farZ - nearZ);
    m->m[0] = scale * sx;
    m->m[1] = 0.0f;
    m->m[2] = 0.0f;
    m->m[3] = 0.0f;
    m->m[4] = 0.0f;
    m->m[5] = scale * sy;
    m->m[6] = 0.0f;
    m->m[7] = 0.0f;
    m->m[8] = 0.0f;
    m->m[9] = 0.0f;
    m->m[10] = z * 16.0f * 70368744177664.0f;
    m->m[11] = 1.0f;
    m->m[12] = 0.0f;
    m->m[13] = 0.0f;
    m->m[14] = w * 16.0f * 70368744177664.0f;
    m->m[15] = 0.0f;
}

void matMakeWorldViewMatrix(Matrix44 *m, float sx, float sy, float scale, float d0, float d1, float nearZ, float farZ)
{
    float a = (d1 - d0) * farZ;
    float w = a * nearZ / (farZ - nearZ);
    float z = d1 - a / (farZ - nearZ);
    m->m[0] = scale * sx;
    m->m[1] = 0.0f;
    m->m[2] = 0.0f;
    m->m[3] = 0.0f;
    m->m[4] = 0.0f;
    m->m[5] = scale * sy;
    m->m[6] = 0.0f;
    m->m[7] = 0.0f;
    m->m[8] = 0.0f;
    m->m[9] = 0.0f;
    m->m[10] = z * 16.0f * 70368744177664.0f;
    m->m[11] = 1.0f;
    m->m[12] = 0.0f;
    m->m[13] = 0.0f;
    m->m[14] = w * 16.0f * 70368744177664.0f;
    m->m[15] = 0.0f;
}

// Signed distance-like dot product of n with (p - a) in the xy plane.
float distanceToPlane2(Point3 *a, Point2 *n, Point3 *p)
{
    float dx = p->x - a->x;
    float dy = p->y - a->y;
    return n->x * dx + n->y * dy;
}

// The angle of the direction (x, y), 65536 to a full turn.
short iatan2(float y, float x)
{
    Point3 unused;              // retail's frame has room for one more local that nothing uses: addiu sp,sp,-32 at 0x15a198
    return (short)(int)(atan2f(y, x) * 10430.378f);
}

// Index of the highest set bit (0 for negative values and for 0 and 1).
int lilog2(long v)
{
    int r = 0;
    int result = 0;
    if (v >= 0) {
        v >>= 1;
        while (v) {
            v >>= 1;
            r++;
        }
        result = r;
    }
    return result;
}

void matMakeTrans(Matrix34 *m, Point3 p)
{
    m->m[0] = 1.0f;
    m->m[1] = 0.0f;
    m->m[2] = 0.0f;
    m->m[3] = 0.0f;
    m->m[4] = 1.0f;
    m->m[5] = 0.0f;
    m->m[6] = 0.0f;
    m->m[7] = 0.0f;
    m->m[8] = 1.0f;
    m->m[9] = p.x;
    m->m[10] = p.y;
    m->m[11] = p.z;
}

// The odd powers reuse one variable (`p`), which is what gives retail's register numbering.

// Cosine of a 16-bit angle (65536 = a full turn): the angle is folded into half a quadrant, sin(x) is taken from a
// series, and cos(2x) = 1 - 2 sin(x)^2 gives the result; the sign follows the quadrant.
float icos(int angle)
{
    float sign = 1.0f;
    short a = angle;
    if ((a ^ (a << 1)) & 0x8000) {
        sign = -1.0f;
        a = (a << 17) >> 17;
    }
    float x = (float)a * 0.0000479369f;
    float x2 = x * x;
    float p = x * x2;
    float s = x - p * 0.16666542f;
    p = p * x2;
    s = s + p * 0.008326326f;
    p = p * x2;
    s = s - p * 0.00018835102f;
    return sign * (1.0f - (s + s) * s);
}

float isin(int angle)
{
    int a = angle - 0x4000;
    float sign = 1.0f;
    a = (short)a;
    if ((a ^ (a << 1)) & 0x8000) {
        sign = -1.0f;
        a = (a << 17) >> 17;
    }
    float x = (float)a * 0.0000479369f;
    float x2 = x * x;
    float p = x * x2;
    float s = x - p * 0.16666542f;
    p = p * x2;
    s = s + p * 0.008326326f;
    p = p * x2;
    s = s - p * 0.00018835102f;
    return sign * (1.0f - (s + s) * s);
}

// Which way round the shortest turn from b to a goes: -1 when a is ahead, 1 otherwise; the angular distance goes to
// *dist when given.
int fastestRotDirection(short a, short b, int *dist)
{
    if (dist) {
        short s = a - b;
        *dist = s < 0 ? -s : s;
    }
    return (short)(a - b) > 0 ? -1 : 1;
}

// fastestRotDirection as retail inlines it into lerpShortRot.
static inline int rotDirection(short a, short b, int *dist)
{
    if (dist) {
        short s = a - b;
        *dist = s < 0 ? -s : s;
    }
    return (short)(a - b) > 0 ? -1 : 1;
}

// icos and isin as retail expands them in the two functions below.
static inline float cosineOf(int angle)
{
    float sign = 1.0f;
    short a = angle;
    if ((a ^ (a << 1)) & 0x8000) {
        sign = -1.0f;
        a = (a << 17) >> 17;
    }
    float x = (float)a * 0.0000479369f;
    float x2 = x * x;
    float p = x * x2;
    float s = x - p * 0.16666542f;
    p = p * x2;
    s = s + p * 0.008326326f;
    float q = p * x2;
    s = s - q * 0.00018835102f;
    return sign * (1.0f - (s + s) * s);
}

static inline float sineOf(int angle)
{
    int a = angle - 0x4000;
    float sign = 1.0f;
    a = (short)a;
    if ((a ^ (a << 1)) & 0x8000) {
        sign = -1.0f;
        a = (a << 17) >> 17;
    }
    float x = (float)a * 0.0000479369f;
    float x2 = x * x;
    float p = x * x2;
    float s = x - p * 0.16666542f;
    p = p * x2;
    s = s + p * 0.008326326f;
    p = p * x2;
    s = s - p * 0.00018835102f;
    return sign * (1.0f - (s + s) * s);
}

// A rotation by `yaw` about the vertical axis at pos.
void matMakeTransYaw(Matrix34 *m, Point3 pos, short yaw)
{
    Point3 unused;              // retail's frame has room for one more local that nothing uses: addiu sp,sp,-32 at 0x157668
    float c = cosineOf(yaw);
    float s = sineOf(yaw);
    m->m[0] = c;
    m->m[1] = s;
    m->m[2] = 0.0f;
    m->m[3] = -s;
    m->m[4] = c;
    m->m[5] = 0.0f;
    m->m[6] = 0.0f;
    m->m[7] = 0.0f;
    m->m[8] = 1.0f;
    m->m[9] = pos.x;
    m->m[10] = pos.y;
    m->m[11] = pos.z;
}

// The same matrix, scaled.
void matMakeTransYawScale(Matrix34 *m, Point3 pos, short yaw, float scale)
{
    Point3 unused;              // retail's frame has room for one more local that nothing uses: addiu sp,sp,-32 at 0x1577d0
    float c = cosineOf(yaw) * scale;
    float s = sineOf(yaw) * scale;
    m->m[0] = c;
    m->m[1] = s;
    m->m[2] = 0.0f;
    m->m[3] = -s;
    m->m[4] = c;
    m->m[5] = 0.0f;
    m->m[6] = 0.0f;
    m->m[7] = 0.0f;
    m->m[8] = scale;
    m->m[9] = pos.x;
    m->m[10] = pos.y;
    m->m[11] = pos.z;
}

// Turns angle a towards b by `speed` times their distance, at least lo and at most hi per call (-1 means no limit).
short lerpShortRot(short a, short b, float speed, float lo, float hi)
{
    int dist;
    int dir = rotDirection(a, b, &dist);
    float step = dist * speed;
    if (lo != -1.0f) {
        if (step < lo)
            step = lo;
    }
    if (hi != -1.0f) {
        if (hi < step)
            step = hi;
    }
    return a + (int)step * dir;
}

int boxIntersects(Box *a, Box *b)
{
    if (a->max.x < b->min.x || a->max.y < b->min.y || a->max.z < b->min.z || a->min.x > b->max.x ||
        a->min.y > b->max.y || a->min.z > b->max.z)
        return 0;
    return 1;
}

// Transforms in by the full 4x4 matrix (row vector convention, translation in the fourth row); returns w.
float matTransform(Point3 *out, Matrix44 *m, Point3 *in)
{
    Point3 t = *in;
    out->x = m->m[0] * t.x + m->m[4] * t.y + m->m[8] * t.z + m->m[12];
    out->y = m->m[1] * t.x + m->m[5] * t.y + m->m[9] * t.z + m->m[13];
    out->z = m->m[2] * t.x + m->m[6] * t.y + m->m[10] * t.z + m->m[14];
    return m->m[3] * t.x + m->m[7] * t.y + m->m[11] * t.z + m->m[15];
}

float matUntransform(Point3 *out, Matrix44 *m, Point3 *in)
{
    Point3 t = *in;
    out->x = m->m[0] * t.x + m->m[1] * t.y + m->m[2] * t.z + m->m[3];
    out->y = m->m[4] * t.x + m->m[5] * t.y + m->m[6] * t.z + m->m[7];
    out->z = m->m[8] * t.x + m->m[9] * t.y + m->m[10] * t.z + m->m[11];
    return m->m[3] * t.x + m->m[7] * t.y + m->m[11] * t.z + m->m[15];
}

Quat *quatMul(Quat *out, Quat *a, Quat *b)
{
    Quat r;
    r.w = a->w * b->w - (a->x * b->x + a->y * b->y + a->z * b->z);
    r.x = a->w * b->x + b->w * a->x + (a->y * b->z - a->z * b->y);
    r.y = a->w * b->y + b->w * a->y + (a->z * b->x - a->x * b->z);
    r.z = a->w * b->z + b->w * a->z + (a->x * b->y - a->y * b->x);
    *out = r;
    return out;
}

// quatMul as retail expands it in quatTransform: *out = a * b.
static inline void quatMulInline(Quat *out, Quat *a, Quat *b)
{
    Quat r;
    r.w = a->w * b->w - (a->x * b->x + a->y * b->y + a->z * b->z);
    r.x = a->w * b->x + b->w * a->x + (a->y * b->z - a->z * b->y);
    r.y = a->w * b->y + b->w * a->y + (a->z * b->x - a->x * b->z);
    r.z = a->w * b->z + b->w * a->z + (a->x * b->y - a->y * b->x);
    *out = r;
}

// Turns the vector v by the quaternion q: q * v * conjugate(q).
Point3 *quatTransform(Point3 *out, Quat *q, Point3 *v)
{
    Quat conj;
    conj.w = q->w;
    conj.x = -q->x;
    conj.y = -q->y;
    conj.z = -q->z;
    Quat p;
    p.w = 0.0f;
    p.x = v->x;
    p.y = v->y;
    p.z = v->z;
    quatMulInline(&p, q, &p);
    quatMulInline(&p, &p, &conj);
    out->x = p.x;
    out->y = p.y;
    out->z = p.z;
    return out;
}

// HSV (each clamped to 0..1) to a packed 0xFFBBGGRR colour: the usual six sectors of the hue circle.
static inline unsigned packColor(float r, float g, float b)
{
    return (unsigned)(r * 255.0f) | ((unsigned)(g * 255.0f) << 8) | ((unsigned)(b * 255.0f) << 16) | 0xFF000000;
}

unsigned hsv(float h, float s, float v)
{
    if (h < 0.0f)
        h = 0.0f;
    if (h > 1.0f)
        h = 1.0f;
    if (s < 0.0f)
        s = 0.0f;
    if (s > 1.0f)
        s = 1.0f;
    if (v < 0.0f)
        v = 0.0f;
    if (v > 1.0f)
        v = 1.0f;
    if (s == 0.0f)
        return packColor(v, v, v);
    h *= 6.0f;
    float p = v * (1.0f - s);
    int i = (int)h;
    float f = h - (float)i;
    float q = v * (1.0f - s * f);
    float t = v * (1.0f - s * (1.0f - f));
    switch (i) {
    case 0:
        return packColor(v, t, p);
    case 1:
        return packColor(q, v, p);
    case 2:
        return packColor(p, v, t);
    case 3:
        return packColor(p, q, v);
    case 4:
        return packColor(t, p, v);
    case 5:
        return packColor(v, p, q);
    }
    return 0xFF000000;
}

// Scales the quaternion to unit length.
void quatNormalize(Quat *q)
{
    float n = q->w * q->w + q->x * q->x + q->y * q->y + q->z * q->z;
    float inv = 1.0f / sqrtf(n);
    q->w *= inv;
    q->x *= inv;
    q->y *= inv;
    q->z *= inv;
}

// Rotation matrix of a quaternion (not required to be unit length: it is scaled by 2 / |q|^2). The products are
// declared in the textbook order (wx wy wz, xx xy xz, yy yz zz), which is the order retail schedules them in.
void quatToMat(Matrix33 *m, Quat *q)
{
    float x = q->x;
    float y = q->y;
    float z = q->z;
    float w = q->w;
    float s = 2.0f / (x * x + y * y + z * z + w * w);
    float xs = x * s;
    float ys = y * s;
    float zs = z * s;
    float wx = w * xs;
    float wy = w * ys;
    float wz = w * zs;
    float xx = x * xs;
    float xy = x * ys;
    float xz = x * zs;
    float yy = y * ys;
    float yz = y * zs;
    float zz = z * zs;
    m->m[0] = 1.0f - (yy + zz);
    m->m[1] = xy + wz;
    m->m[2] = xz - wy;
    m->m[3] = xy - wz;
    m->m[4] = 1.0f - (xx + zz);
    m->m[5] = yz + wx;
    m->m[6] = xz + wy;
    m->m[7] = yz - wx;
    m->m[8] = 1.0f - (xx + yy);
}

// The same rotation in a Matrix34, with a zero translation.
void quatToMat(Matrix34 *m, Quat *q)
{
    float x = q->x;
    float y = q->y;
    float z = q->z;
    float w = q->w;
    m->m[11] = 0.0f;
    m->m[9] = 0.0f;
    m->m[10] = 0.0f;
    float s = 2.0f / (x * x + y * y + z * z + w * w);
    float xs = x * s;
    float ys = y * s;
    float zs = z * s;
    float wx = w * xs;
    float wy = w * ys;
    float wz = w * zs;
    float xx = x * xs;
    float xy = x * ys;
    float xz = x * zs;
    float yy = y * ys;
    float yz = y * zs;
    float zz = z * zs;
    m->m[0] = 1.0f - (yy + zz);
    m->m[1] = xy + wz;
    m->m[2] = xz - wy;
    m->m[3] = xy - wz;
    m->m[4] = 1.0f - (xx + zz);
    m->m[5] = yz + wx;
    m->m[6] = xz + wy;
    m->m[7] = yz - wx;
    m->m[8] = 1.0f - (xx + yy);
}

// quatToMat's rotation written as three columns of four floats (the fourth entry of each is zero).
void quatToVUMat(VUMatrix34 *m, Quat *q)
{
    float x = q->x;
    float y = q->y;
    float z = q->z;
    float w = q->w;
    m->m[11] = 0.0f;
    m->m[3] = 0.0f;
    m->m[7] = 0.0f;
    float s = 2.0f / (x * x + y * y + z * z + w * w);
    float xs = x * s;
    float ys = y * s;
    float zs = z * s;
    float wx = w * xs;
    float wy = w * ys;
    float wz = w * zs;
    float xx = x * xs;
    float xy = x * ys;
    float xz = x * zs;
    float yy = y * ys;
    float yz = y * zs;
    float zz = z * zs;
    m->m[0] = 1.0f - (yy + zz);
    m->m[4] = xy + wz;
    m->m[8] = xz - wy;
    m->m[1] = xy - wz;
    m->m[5] = 1.0f - (xx + zz);
    m->m[9] = yz + wx;
    m->m[2] = xz + wy;
    m->m[6] = yz - wx;
    m->m[10] = 1.0f - (xx + yy);
}

// Quaternion of a rotation by `angle` (65536 = a full turn) round the axis (x, y, z), which need not be unit length.
void makeQuaternion(Quat *q, short angle, float x, float y, float z)
{
    float inv = 1.0f / sqrtf(x * x + y * y + z * z);
    int half = angle >> 1;
    float c = icos(half);
    float s = isin(half);
    q->w = c;
    s = s * inv;
    q->x = s * x;
    q->y = s * y;
    q->z = s * z;
}

extern short noiseTable[256];

// One-dimensional value noise: x has four fractional bits; the table entries are interpolated linearly.
static inline float noiseAt(int x)
{
    float f = (float)(x & 15) * (1.0f / 16.0f);
    int i = x >> 4;
    float a = noiseTable[i & 255];
    float b = noiseTable[(i + 1) & 255];
    return (a * (1.0f - f) + b * f) * (1.0f / 32768.0f);
}

float ef1Noise(int x)
{
    return noiseAt(x);
}

extern unsigned int eRandState;

// Fills the noise table: four octaves; each walks a linear ramp towards a new random value every 2^j entries (the last
// 15 entries ramp to 0 so that the table wraps), and the entry is the sum of the octaves weighted by powf(1 << (3 - j), -1).
void initNoiseTable()
{
#ifndef FAYDARK_PC
    float v[4], d[4], w[4];
#else
    float v[4] = {}, d[4], w[4];        // the loop below only clears v[0]; on the PS2 the others start with what lies on the stack
#endif
    for (int i = 0; i < 4; i++) {
        w[i] = powf((float)(1 << (3 - i)), -1.0f);
        v[0] = 0.0f;
        d[0] = 0.0f;
    }
    int k = 0;
    for (int n = 0; n < 256; n++) {
        for (int j = 0; j < 4; j++) {
            int bit = 1 << j;
            if (((bit - 1) & k) == 0) {
                eRandState = eRandState * 0x19660D + 0x3C6EF35F;
                float r = (float)(int)(eRandState >> 16) * (1.0f / 65536.0f) - 0.5f;
                if (n >= 241)
                    r = 0.0f;
                d[j] = (r - v[j]) * (1.0f / bit);
            }
            v[j] += d[j];
        }
        k++;
        float sum = 0.0f;
        for (int m = 0; m < 4; m++)
            sum += v[m] * w[m];
        noiseTable[n] = (int)(sum * 4e+4f);
    }
}

// Three noise samples along a line: x, x + step and x + 2 * step. Built with the Point3 constructor so that the result
// goes straight into the return buffer (a named local is copied out).
Point3 ef1Noisev(int x, int step)
{
    return Point3(noiseAt(x), noiseAt(x + step), noiseAt(x + step + step));
}


float rayHit(Point3 *p, Point3 *dir, Point3 *c, Point3 *n)
{
    float facing = dir->x * n->x + dir->y * n->y + dir->z * n->z;
    float t = n->x * (p->x - c->x) + n->y * (p->y - c->y) + n->z * (p->z - c->z);
    if (facing >= 0.0f || t < 0.0f)
        return -1.0f;
    Point3 w;
    w = *n * t;
    float k = -(w.x * dir->x + w.y * dir->y + w.z * dir->z);
    float hit;
    if (fabsf(k) > 0.001f)
        hit = t * (t / k);
    else
        hit = t * (t * 1000.0001f);
    return hit;
}



// `float t[4]` before the `nxt` table puts the table copy at sp+16, `s` is one variable for both branches, and the
// elements are reached through `mat->m` at every use (a local row pointer swaps the operands of the address adds).
// The usual rotation-matrix to quaternion conversion (largest diagonal element picks the axis).
void matToQuaternion(Quat *q, Matrix34 *mat)
{
    float t[4];
    float s;
    int nxt[3] = {1, 2, 0};
    float trace = mat->m[0] + mat->m[4] + mat->m[8];
    if (trace > 0.0f) {
        s = sqrtf(trace + 1.0f);
        q->w = s * 0.5f;
        s = 0.5f / s;
        q->x = (mat->m[5] - mat->m[7]) * s;
        q->y = (mat->m[6] - mat->m[2]) * s;
        q->z = (mat->m[1] - mat->m[3]) * s;
        return;
    }
    int i = 0;
    if (mat->m[0] < mat->m[4])
        i = 1;
    if (mat->m[i * 4] < mat->m[8])
        i = 2;
    int j = nxt[i];
    int k = nxt[j];
    s = sqrtf(mat->m[i * 4] - (mat->m[j * 4] + mat->m[k * 4]) + 1.0f);
    t[i] = s * 0.5f;
    if (s != 0.0f)
        s = 0.5f / s;
    t[3] = (mat->m[j * 3 + k] - mat->m[k * 3 + j]) * s;
    t[j] = (mat->m[i * 3 + j] + mat->m[j * 3 + i]) * s;
    t[k] = (mat->m[i * 3 + k] + mat->m[k * 3 + i]) * s;
    q->x = t[0];
    q->y = t[1];
    q->z = t[2];
    q->w = t[3];
}


// Inverts through the 4x4 inverse: the 3x4 matrix is widened with a (0, 0, 0, 1) column.
void matInvert(Matrix34 *out, Matrix34 *in)
{
    Matrix44 t;
    for (int i = 0; i < 4; i++) {
        t.m[i * 4] = in->m[i * 3];
        t.m[i * 4 + 1] = in->m[i * 3 + 1];
        t.m[i * 4 + 2] = in->m[i * 3 + 2];
    }
    t.m[3] = 0.0f;
    t.m[15] = 1.0f;
    t.m[7] = 0.0f;
    t.m[11] = 0.0f;
    matInvert(&t, &t);
    for (int i = 0; i < 4; i++) {
        out->m[i * 3] = t.m[i * 4];
        out->m[i * 3 + 1] = t.m[i * 4 + 1];
        out->m[i * 3 + 2] = t.m[i * 4 + 2];
    }
}

void matRot(Matrix34 *a, int axis, short angle);

// Builds the matrix the slow way: identity at pos, rotated by yaw (a quarter turn ahead), pitch and roll, then scaled.
void matMakeYPRScale34_ReallySlow(Matrix34 *m, Point3 pos, short yaw, short pitch, short roll, float scale)
{
    Point3 unused;              // retail's frame has room for one more local that nothing uses: addiu sp,sp,-80 at 0x157940
    float zero = 0.0f;
    float one = 1.0f;
    m->m[0] = one;
    m->m[1] = zero;
    m->m[2] = zero;
    m->m[3] = zero;
    m->m[4] = one;
    m->m[5] = zero;
    m->m[6] = zero;
    m->m[7] = zero;
    m->m[8] = one;
    m->m[9] = pos.x;
    m->m[10] = pos.y;
    m->m[11] = pos.z;
    matRot(m, 2, yaw + 0x4000);
    matRot(m, 1, pitch);
    matRot(m, 0, roll);
    m->m[0] *= scale;
    m->m[1] *= scale;
    m->m[2] *= scale;
    m->m[3] *= scale;
    m->m[4] *= scale;
    m->m[5] *= scale;
    m->m[6] *= scale;
    m->m[7] *= scale;
    m->m[8] *= scale;
}

// The box that bounds the transformed corners (the corners are transformed in place, then each axis is put back in
// min/max order).
void boxTransform(Box *b, Matrix34 *m)
{
    transformPoint(&b->min, m, &b->min);
    transformPoint(&b->max, m, &b->max);
    if (b->max.x < b->min.x) {
        float t = b->min.x;
        b->min.x = b->max.x;
        b->max.x = t;
    }
    if (b->max.y < b->min.y) {
        float t = b->min.y;
        b->min.y = b->max.y;
        b->max.y = t;
    }
    if (b->max.z < b->min.z) {
        float t = b->min.z;
        b->min.z = b->max.z;
        b->max.z = t;
    }
}

