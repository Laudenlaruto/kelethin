// What a processor does in its own way, and the game's own mathematics, one small function each. Compiled like the game (port/cc.py); same.cpp calls them.
#include "port/mathtest/same.h"
#include "src/main/bodystruct.h"
#include "src/main/math3d.h"
#include "src/ptrint.h"

void matMakeViewMatrix(Matrix44 *m, float sx, float sy, float scale, float d0, float d1, float nearZ, float farZ);
void matMakeCharViewMatrix(Matrix44 *m, float sx, float sy, float scale, float d0, float d1, float nearZ, float farZ);
void matMakeWorldViewMatrix(Matrix44 *m, float sx, float sy, float scale, float d0, float d1, float nearZ, float farZ);
float distanceToPlane2(Point3 *a, Point2 *n, Point3 *p);
short iatan2(float y, float x);
int lilog2(long v);
int ilog2(unsigned int x);
void matMakeTrans(Matrix34 *m, Point3 p);
float icos(int angle);
float isin(int angle);
int fastestRotDirection(short a, short b, int *dist);
void matMakeTransYaw(Matrix34 *m, Point3 pos, short yaw);
void matMakeTransYawScale(Matrix34 *m, Point3 pos, short yaw, float scale);
void matMakeYPRScale34_ReallySlow(Matrix34 *m, Point3 pos, short yaw, short pitch, short roll, float scale);
short lerpShortRot(short a, short b, float speed, float lo, float hi);
Quat *quatMul(Quat *out, Quat *a, Quat *b);
Point3 *quatTransform(Point3 *out, Quat *q, Point3 *v);
unsigned hsv(float h, float s, float v);
void quatNormalize(Quat *q);
void quatToMat(Matrix33 *m, Quat *q);
void quatToMat(Matrix34 *m, Quat *q);
void makeQuaternion(Quat *q, short angle, float x, float y, float z);
float rayHit(Point3 *p, Point3 *dir, Point3 *c, Point3 *n);
void matToQuaternion(Quat *q, Matrix34 *mat);
void matPostRot(Matrix33 *a, int axis, short angle);
void matPostRot(Matrix34 *a, int axis, short angle);
void matRot(Matrix33 *a, int axis, short angle);
void matRot(Matrix34 *a, int axis, short angle);
void matRot(Matrix44 *a, int axis, short angle);
void matScale(Matrix34 *a, float s);
void matScale(Matrix44 *a, float s);
void matScale(Matrix34 *a, float x, float y, float z);
void evalHermite3D(float t, Point3 *p0, Point3 *p1, Point3 *m0, Point3 *m1, Point3 *out);
void evalHermite3DDYDX(float t, Point3 *p0, Point3 *p1, Point3 *m0, Point3 *m1, Point3 *out);
int extractRotation(Quat *q);
void findContactForces(int n, float *acc, float *a, float *f);
void getBoundingSphere(Point3 *pts, int n, Point3 *center, float *radius);
void quaternionToMatrixT(Matrix33 *m, Quat *q);
void quaternionToMatrix(float *m, Quat *q);
void P_GetSplineTrailPos(Point3 *pts, int n, float t, Point3 *pos, Point3 *tangent);
int segmentLineHit(Point3 *a, Point3 *b, Point3 *dir, Point3 *to, Point3 *from, Point3 *hit);
unsigned colorScale(float scale, unsigned color);
unsigned int colorScale(unsigned int color, float f);
unsigned int lerpColor(unsigned int a, unsigned int b, float t);

extern "C" {
float ps2_sqrtf(float);
double ps2_sqrt(double), ps2_acos(double), ps2_atan(double), ps2_atan2(double, double), ps2_cos(double), ps2_sin(double), ps2_pow(double, double), ps2_log(double), ps2_log10(double), ps2_fmod(double, double),
    ps2_floor(double), ps2_ceil(double), ps2_fabs(double), ps2_scalbn(double, int), ps2_copysign(double, double);
float ps2_acosf(float), ps2_atanf(float), ps2_atan2f(float, float), ps2_cosf(float), ps2_sinf(float), ps2_tanf(float), ps2_powf(float, float), ps2_expf(float), ps2_fmodf(float, float), ps2_floorf(float),
    ps2_ceilf(float), ps2_fabsf(float), ps2_scalbnf(float, int), ps2_copysignf(float, float);
}

#define TEST(name) static void name(const In &in, Out &out)
#define P(n) ((Point3 *)(in.f + (n)))

// ---- the processor

TEST(addition) { for (int k = 0; k < 32; k++) out.f[k] = in.f[k] + in.f[k + 32]; }
TEST(subtraction) { for (int k = 0; k < 32; k++) out.f[k] = in.f[k] - in.f[k + 32]; }
TEST(multiplication) { for (int k = 0; k < 32; k++) out.f[k] = in.f[k] * in.f[k + 32]; }
TEST(division) { for (int k = 0; k < 32; k++) out.f[k] = in.f[k] / in.f[k + 32]; }
TEST(squareRoot) { for (int k = 0; k < 64; k++) out.f[k] = ps2_sqrtf(in.f[k]); }
TEST(doubles)
{
    for (int k = 0; k < 4; k++) {
        out.d[k] = in.d[k] + in.d[k + 4];
        out.d[k + 4] = in.d[k] - in.d[k + 4];
        out.d[k + 8] = in.d[k] * in.d[k + 4];
        out.d[k + 12] = in.d[k] / in.d[k + 4];
    }
}
TEST(singleAndDouble)
{
    for (int k = 0; k < 16; k++) {
        out.d[k] = in.f[k];
        out.f[k] = (float)in.d[k];
    }
}
TEST(negative)
{
    for (int k = 0; k < 16; k++) {
        out.f[k] = -in.f[k];
        out.f[k + 16] = __builtin_fabsf(in.f[k]);
        out.f[k + 32] = in.f[k] * 2.0f;
        out.f[k + 48] = in.f[k] * -1.0f;
        out.d[k] = -in.d[k];
    }
}

// By way of memory: what does not fit into a short integer keeps its upper bits on the Mac when it is used as an int at once, and on no other machine.
template <class T> inline void whole(const In &in, Out &out)
{
    for (int k = 0; k < 16; k++) {
        volatile T kept[4] = {(T)in.f[k], (T)in.d[k], (T)in.f[k + 16], (T)(in.f[k + 32] * 0.25f)};
        for (int i = 0; i < 4; i++) out.i[k + 16 * i] = kept[i];
    }
}
TEST(toChar) { whole<signed char>(in, out); }
TEST(toByte) { whole<unsigned char>(in, out); }
TEST(toShort) { whole<short>(in, out); }
TEST(toUnsignedShort) { whole<unsigned short>(in, out); }
TEST(toInt) { whole<int>(in, out); }
TEST(toUnsigned) { whole<unsigned>(in, out); }
TEST(toLong) { whole<long>(in, out); }
TEST(toUnsignedLong) { whole<unsigned long>(in, out); }
TEST(fromWhole)
{
    for (int k = 0; k < 8; k++) {
        out.f[k] = in.i[k];
        out.f[k + 8] = (unsigned)in.i[k];
        out.f[k + 16] = (short)in.i[k];
        out.f[k + 24] = (unsigned short)in.i[k];
        out.f[k + 32] = (signed char)in.i[k];
        out.f[k + 40] = (unsigned char)in.i[k];
        out.f[k + 48] = in.l[k];
        out.f[k + 56] = (unsigned long)in.l[k];
    }
    for (int k = 0; k < 4; k++) {
        out.d[k] = in.i[k];
        out.d[k + 4] = (unsigned)in.i[k];
        out.d[k + 8] = in.l[k];
        out.d[k + 12] = (unsigned long)in.l[k];
    }
}

template <class T, class S> inline void parts(const S *a, Out &out)
{
    for (int k = 0; k < 8; k++) {
        out.i[k] = (T)((T)a[k] / (T)a[k + 8]);
        out.i[k + 8] = (T)((T)a[k] % (T)a[k + 8]);
        out.i[k + 16] = (T)((T)1000 / (T)a[k]);
        out.i[k + 24] = (T)((T)1000 % (T)a[k]);
    }
}
TEST(divideInt) { parts<int>(in.i, out); }
TEST(divideUnsigned) { parts<unsigned>(in.i, out); }
TEST(divideShort) { parts<short>(in.i, out); }
TEST(divideUnsignedShort) { parts<unsigned short>(in.i, out); }
TEST(divideChar) { parts<signed char>(in.i, out); }
TEST(divideLong) { parts<long>(in.l, out); }
TEST(divideUnsignedLong) { parts<unsigned long>(in.l, out); }
TEST(shifts)
{
    for (int k = 0; k < 8; k++) {
        int by = in.i[k + 8];
        out.i[k] = in.i[k] << by;
        out.i[k + 8] = in.i[k] >> by;
        out.i[k + 16] = (unsigned)in.i[k] >> by;
        out.i[k + 24] = in.l[k] << by;
        out.i[k + 32] = in.l[k] >> by;
        out.i[k + 40] = (unsigned long)in.l[k] >> by;
        out.i[k + 48] = (in.i[k] >> by & 1) + (1 << by) * 2 + (in.l[k] & 1L << by ? 4 : 0);
        out.i[k + 56] = ((unsigned char)in.i[k] >> by) + ((short)in.i[k] << by) * 256;
    }
}
TEST(compared)
{
    for (int k = 0; k < 32; k++) {
        float a = in.f[k], b = in.f[k + 32];
        out.i[k] = (a < b) | (a <= b) << 1 | (a > b) << 2 | (a >= b) << 3 | (a == b) << 4 | (a != b) << 5 | !(a < b) << 6 | !(a <= b) << 7 | !(a > b) << 8 | !(a >= b) << 9 | (a < 0.0f) << 10 | !b << 11;
        if (a < b) out.i[k] |= 1 << 12;
        if (!(b > a)) out.i[k] |= 1 << 13;
        if (a == 0.0f || b >= 1.0f) out.i[k] |= 1 << 14;
    }
    for (int k = 0; k < 8; k++) {
        double a = in.d[k], b = in.d[k + 8];
        out.i[k + 32] = (a < b) | (a <= b) << 1 | (a > b) << 2 | (a >= b) << 3 | (a == b) << 4 | (a != b) << 5 | !(a < b) << 6 | !(a <= b) << 7;
    }
}
TEST(lesserAndGreater)
{
    for (int k = 0; k < 8; k++) {
        float a = in.f[k], b = in.f[k + 32];
        out.f[k] = a < b ? a : b;
        out.f[k + 8] = a > b ? a : b;
        out.f[k + 16] = a <= b ? b : a;
        out.f[k + 24] = a >= b ? b : a;
        out.f[k + 32] = LESSER(a, b);
        out.f[k + 40] = GREATER(a, b);
        out.f[k + 48] = a;
        TO_LESSER(out.f[k + 48], b);
        TO_GREATER(out.f[k + 48], 0.0f);
        float c = in.f[k + 16];
        if (c < 0.0f) c = 0.0f;
        if (c > 1.0f) c = 1.0f;
        out.f[k + 56] = c;
        out.f[k + 64] = a < 0.0f ? -a : a;
        out.d[k] = in.d[k] < in.d[k + 8] ? in.d[k] : in.d[k + 8];
        out.d[k + 8] = in.d[k] > in.d[k + 8] ? in.d[k] : in.d[k + 8];
    }
}

// A function that returns something short, called by one who takes it for an int
extern "C" __attribute__((noinline)) short someShort(int x) { return x; }
extern "C" __attribute__((noinline)) char someChar(int x) { return x; }
extern "C" __attribute__((noinline)) unsigned char someByte(const int *x) { return x[1] + x[0]; }
extern "C" __attribute__((noinline)) bool someBool(int x) { return x & 4; }
TEST(shortResults)
{
    int (*volatile a)(int) = (int (*)(int))someShort, (*volatile b)(int) = (int (*)(int))someChar, (*volatile c)(const int *) = (int (*)(const int *))someByte, (*volatile d)(int) = (int (*)(int))someBool;
    for (int k = 0; k < 8; k++) {
        out.i[k] = a(in.i[k]);
        out.i[k + 8] = b(in.i[k]);
        out.i[k + 16] = c(in.i + k);
        out.i[k + 24] = d(in.i[k]);
    }
}
TEST(characters)
{
    for (int k = 0; k < 16; k++) {
        char c = in.i[k];
        out.i[k] = c;
        out.i[k + 16] = c < 0;
        out.i[k + 32] = c >> 3;
        out.i[k + 48] = (unsigned)c / 3;
    }
}

// ---- the C library

#define ONE(name) TEST(library_##name) { for (int k = 0; k < 16; k++) out.d[k] = ps2_##name(in.d[k]); }
#define ONEF(name) TEST(library_##name) { for (int k = 0; k < 64; k++) out.f[k] = ps2_##name(in.f[k]); }
#define TWO(name) TEST(library_##name) { for (int k = 0; k < 8; k++) out.d[k] = ps2_##name(in.d[k], in.d[k + 8]); }
#define TWOF(name) TEST(library_##name) { for (int k = 0; k < 32; k++) out.f[k] = ps2_##name(in.f[k], in.f[k + 32]); }
ONE(sqrt) ONE(acos) ONE(atan) ONE(cos) ONE(sin) ONE(log) ONE(log10) ONE(floor) ONE(ceil) ONE(fabs) TWO(atan2) TWO(pow) TWO(fmod) TWO(copysign)
ONEF(acosf) ONEF(atanf) ONEF(cosf) ONEF(sinf) ONEF(tanf) ONEF(expf) ONEF(floorf) ONEF(ceilf) ONEF(fabsf) TWOF(atan2f) TWOF(powf) TWOF(fmodf) TWOF(copysignf)
TEST(library_scalbn)
{
    for (int k = 0; k < 16; k++) {
        out.d[k] = ps2_scalbn(in.d[k], in.i[k] >> 20);
        out.f[k] = ps2_scalbnf(in.f[k], in.i[k] >> 23);
    }
}

// ---- the game

TEST(game_hermite)
{
    for (int k = 0; k < 12; k++) out.f[k] = evalHermite(in.f[k], in.f[k + 12], in.f[k + 24], in.f[k + 36], in.f[k + 48]);
    evalHermite3D(in.f[0], P(3), P(6), P(9), P(12), (Point3 *)(out.f + 12));
    evalHermite3DDYDX(in.f[0], P(3), P(6), P(9), P(12), (Point3 *)(out.f + 15));
}
TEST(game_multiply)
{
    matMul((Matrix33 *)out.f, (Matrix33 *)in.f, (Matrix33 *)(in.f + 16));
    matMul((Matrix34 *)(out.f + 9), (Matrix34 *)in.f, (Matrix34 *)(in.f + 16));
    matMul((Matrix34 *)(out.f + 21), (Matrix33 *)in.f, (Matrix34 *)(in.f + 16));
    matMul((Matrix44 *)(out.f + 33), (Matrix44 *)in.f, (Matrix44 *)(in.f + 16));
    matMul((Matrix44 *)(out.f + 49), (Matrix34 *)in.f, (Matrix44 *)(in.f + 16));
}
TEST(game_transform)
{
    Point3 *o = (Point3 *)out.f;
    matTransform(o, (Matrix33 *)in.f, P(16));
    matTransform(o + 1, (Matrix34 *)in.f, P(16));
    out.f[60] = matTransform(o + 2, (Matrix44 *)in.f, P(16));
    matUntransform(o + 3, (Matrix33 *)in.f, P(16));
    out.f[61] = matUntransform(o + 4, (Matrix44 *)in.f, P(16));
    matTransform34Vec(o + 5, (Matrix34 *)in.f, P(16));
    matUntransform34Vec(o + 6, (Matrix34 *)in.f, P(16));
    matTranspose((Matrix33 *)(o + 7), (Matrix33 *)in.f);
    matConvertToGL(out.f + 30, (Matrix33 *)in.f, P(16));
}
TEST(game_invert)
{
    matInvert((Matrix34 *)out.f, (Matrix34 *)in.f);
    matInvert((Matrix44 *)(out.f + 12), (Matrix44 *)in.f);
}
TEST(game_make)
{
    matMakeTrans((Matrix34 *)out.f, *P(0));
    matMakeTransYaw((Matrix34 *)(out.f + 12), *P(3), in.i[0]);
    matMakeTransYawScale((Matrix34 *)(out.f + 24), *P(6), in.i[1], in.f[9]);
    matMakeYPRScale34_ReallySlow((Matrix34 *)(out.f + 36), *P(10), in.i[2], in.i[3], in.i[4], in.f[13]);
}
TEST(game_view)
{
    matMakeViewMatrix((Matrix44 *)out.f, in.f[0], in.f[1], in.f[2], in.f[3], in.f[4], in.f[5], in.f[6]);
    matMakeCharViewMatrix((Matrix44 *)(out.f + 16), in.f[0], in.f[1], in.f[2], in.f[3], in.f[4], in.f[5], in.f[6]);
    matMakeWorldViewMatrix((Matrix44 *)(out.f + 32), in.f[0], in.f[1], in.f[2], in.f[3], in.f[4], in.f[5], in.f[6]);
}
TEST(game_rotate)
{
    for (int k = 0; k < 64; k++) out.f[k] = in.f[k];
    matRot((Matrix33 *)out.f, in.i[0] & 1, in.i[1]);
    matRot((Matrix34 *)(out.f + 9), 2, in.i[2]);
    matRot((Matrix44 *)(out.f + 21), in.i[3] & 1, in.i[4]);
    matPostRot((Matrix33 *)(out.f + 37), in.i[5] & 1, in.i[6]);
    matPostRot((Matrix34 *)(out.f + 46), 2, in.i[7]);
    matTrans((Matrix34 *)(out.f + 46), in.f[0], in.f[1], in.f[2]);
    matScale((Matrix34 *)(out.f + 9), in.f[3]);
    matScale((Matrix34 *)(out.f + 46), in.f[4], in.f[5], in.f[6]);
    matScale((Matrix44 *)(out.f + 21), in.f[7]);
    matTrans((Matrix44 *)(out.f + 21), in.f[8], in.f[9], in.f[10]);
}
TEST(game_angles)
{
    for (int k = 0; k < 16; k++) {
        out.f[k] = icos(in.i[k]);
        out.f[k + 16] = isin(in.i[k]);
        out.i[k] = iatan2(in.f[k], in.f[k + 16]);
        out.i[k + 16] = lerpShortRot(in.i[k], in.i[15 - k], in.f[k], in.f[k + 16], in.f[k + 32]);
    }
    for (int k = 0; k < 8; k++) {
        int far;
        out.i[k + 32] = fastestRotDirection(in.i[k], in.i[k + 8], &far);
        out.i[k + 40] = far;
        out.i[k + 48] = ilog2(in.i[k] & 0x7FFFFFFF);
        out.i[k + 56] = lilog2(in.l[k] & 0x7FFFFFFFFFFFFFFFL);
    }
}
TEST(game_quaternions)
{
    Quat q = *(Quat *)in.f, r = *(Quat *)(in.f + 32);
    quatMul((Quat *)out.f, &q, &r);
    quatTransform((Point3 *)(out.f + 4), &q, P(16));
    quatToMat((Matrix33 *)(out.f + 7), &q);
    quatToMat((Matrix34 *)(out.f + 16), &r);
    makeQuaternion((Quat *)(out.f + 28), in.i[0], in.f[4], in.f[5], in.f[6]);
    matToQuaternion((Quat *)(out.f + 32), (Matrix34 *)in.f);
    quaternionToMatrixT((Matrix33 *)(out.f + 36), &q);
    quaternionToMatrix(out.f + 45, &r);
    *(Quat *)(out.f + 57) = q;
    out.i[0] = extractRotation((Quat *)(out.f + 57));
    quatNormalize(&r);
    *(Quat *)(out.f + 61) = r;
}
TEST(game_distances)
{
    out.f[0] = distanceToPlane(P(0), P(3), P(6));
    out.f[1] = distanceToPlane2(P(0), (Point2 *)(in.f + 3), P(6));
    out.f[2] = rayHit(P(0), P(3), P(6), P(9));
    out.i[0] = segmentLineHit(P(0), P(3), P(6), P(9), P(12), (Point3 *)(out.f + 3));
}
TEST(game_sphere) { getBoundingSphere(P(0), 20, (Point3 *)out.f, out.f + 3); }
TEST(game_spline)
{
    for (int k = 0; k < 8; k++) P_GetSplineTrailPos(P(0), 8, in.f[24 + k] * 0.25f, (Point3 *)(out.f + 6 * k), (Point3 *)(out.f + 6 * k + 3));
}
static void contacts(const In &in, int n, float *forces, float *each)
{
    // what it gets in the game: how much each point hinders each other, the same both ways, and itself most
    float a[16 * 16];
    for (int i = 0; i < n; i++) {
        each[i] = in.f[40 + i];
        for (int j = 0; j < n; j++) {
            float s = i == j ? 1.0f : 0.0f;
            for (int k = 0; k < 6; k++) s += in.f[3 * i + k] * in.f[3 * j + k] * (n == 5 ? 0.001953125f : 0.0001220703125f);
            a[i * n + j] = s;
        }
    }
    findContactForces(n, each, a, forces);
}
TEST(game_contacts)
{
    contacts(in, 5, out.f, out.f + 5);
    contacts(in, 16, out.f + 16, out.f + 48);
}
TEST(game_colors)
{
    for (int k = 0; k < 16; k++) {
        out.i[k] = hsv(in.f[k], in.f[k + 16], in.f[k + 32]);
        out.i[k + 16] = colorScale(in.f[k], (unsigned)in.i[k]);
        out.i[k + 32] = colorScale((unsigned)in.i[k], in.f[k + 16]);
        out.i[k + 48] = lerpColor(in.i[k], in.i[15 - k], in.f[k + 32]);
    }
}

#define T(name, most) {#name, name, most}
Test gameTests[] = {
    T(addition, ANY), T(subtraction, ANY), T(multiplication, ANY), T(division, ANY), T(squareRoot, ANY), T(doubles, ANY), T(singleAndDouble, ANY), T(negative, ANY), T(toChar, ANY), T(toByte, ANY),
    T(toShort, ANY), T(toUnsignedShort, ANY), T(toInt, ANY), T(toUnsigned, ANY), T(toLong, ANY), T(toUnsignedLong, ANY), T(fromWhole, ANY), T(divideInt, ANY), T(divideUnsigned, ANY),
    T(divideShort, ANY), T(divideUnsignedShort, ANY), T(divideChar, ANY), T(divideLong, ANY), T(divideUnsignedLong, ANY), T(shifts, ANY), T(compared, ANY), T(lesserAndGreater, ANY),
    T(shortResults, ANY), T(characters, ANY),
    T(library_sqrt, ANY), T(library_acos, ANY), T(library_atan, ANY), T(library_cos, ANY), T(library_sin, ANY), T(library_log, ANY), T(library_log10, ANY), T(library_floor, ANY), T(library_ceil, ANY),
    T(library_fabs, ANY), T(library_atan2, ANY), T(library_pow, ANY), T(library_fmod, ANY), T(library_copysign, ANY), T(library_acosf, ANY), T(library_atanf, ANY), T(library_cosf, ANY),
    T(library_sinf, ANY), T(library_tanf, ANY), T(library_expf, ANY), T(library_floorf, ANY), T(library_ceilf, ANY), T(library_fabsf, ANY), T(library_atan2f, ANY), T(library_powf, ANY),
    T(library_fmodf, ANY), T(library_copysignf, ANY), T(library_scalbn, ANY),
    T(game_hermite, ANY), T(game_multiply, ANY), T(game_transform, ANY), T(game_invert, ANY), T(game_make, ANY), T(game_view, ANY), T(game_rotate, ANY), T(game_angles, ANY), T(game_quaternions, ANY),
    T(game_distances, ANY), T(game_sphere, ANY), T(game_spline, TAME), T(game_contacts, TAME), T(game_colors, ANY),
    {0, 0, TAME},
};
