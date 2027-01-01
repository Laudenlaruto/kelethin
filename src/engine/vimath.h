// Snowblind engine math types (VIVect3, VIBBox...). Layouts and methods as retail uses them; inline methods are
// the ones retail shows inlined (an inline operator[] gives the unfolded `addiu v0,zero,4; addu` indexing).
#ifndef VIMATH_H
#define VIMATH_H

// On a PC the classes have no copy constructors of their own: they copy member by member anyway, and a class that has one is returned in another way
// (arm64, x86-64), so files that see it and files that do not could not call each other. The PS2's compiler makes no such difference.

class VIMatrix44;
class VIVect3D;

extern "C" {
float sqrtf(float);
float sinf(float);
float cosf(float);
float acosf(float);
float atan2f(float, float);
double sin(double);
double cos(double);
double sqrt(double);
double acos(double);
double atan2(double, double);
}

class VIVect3 {
public:
    float x, y, z;

    VIVect3() { x = 0.0f; y = 0.0f; z = 0.0f; }
    VIVect3(float ax, float ay, float az) { x = ax; y = ay; z = az; }
#if defined(VIVECT3_COPY) && !defined(FAYDARK_PC)
    VIVect3(const VIVect3 &v) { x = v.x; y = v.y; z = v.z; }
#endif

    VIVect3 &operator=(const VIVect3 &v) { x = v.x; y = v.y; z = v.z; return *this; }
    VIVect3 &operator=(const VIVect3D &v);
    void Set(float ax, float ay, float az) { x = ax; y = ay; z = az; }

    float &operator[](int i) { return (&x)[i]; }
    const float &operator[](int i) const { return (&x)[i]; }

    VIVect3 operator+(const VIVect3 &v) const { return VIVect3(x + v.x, y + v.y, z + v.z); }
    VIVect3 operator-(const VIVect3 &v) const { return VIVect3(x - v.x, y - v.y, z - v.z); }
    VIVect3 operator*(float s) const { return VIVect3(x * s, y * s, z * s); }
    VIVect3 &operator+=(const VIVect3 &v) { x += v.x; y += v.y; z += v.z; return *this; }
    VIVect3 &operator-=(const VIVect3 &v) { x -= v.x; y -= v.y; z -= v.z; return *this; }
    VIVect3 &operator*=(const VIVect3 &v) { x *= v.x; y *= v.y; z *= v.z; return *this; }
    VIVect3 &operator*=(float s) { x *= s; y *= s; z *= s; return *this; }
    void AddScaled(const VIVect3 &v, float s) { x += v.x * s; y += v.y * s; z += v.z * s; }
#ifdef VIVECT3_SUBSCALED
    void SubScaled(const VIVect3 &v, float s) { x -= v.x * s; y -= v.y * s; z -= v.z * s; }
#endif
#ifdef VIVECT3_CROSS
    void Cross(const VIVect3 &a, const VIVect3 &b)
    {
        x = a.y * b.z - a.z * b.y;
        y = -a.x * b.z + a.z * b.x;
        z = a.x * b.y - a.y * b.x;
    }
#endif
    float Dot(const VIVect3 &v) const { return x * v.x + y * v.y + z * v.z; }
    // cross product
    VIVect3 operator^(const VIVect3 &v) const { return VIVect3(y * v.z - z * v.y, -x * v.z + z * v.x, x * v.y - y * v.x); }

    // (v - c) * s + c: scaled about c
    void ScaleAbout(const VIVect3 &c, float s)
    {
        x = (x - c.x) * s + c.x;
        y = (y - c.y) * s + c.y;
        z = (z - c.z) * s + c.z;
    }
    void ScaleAbout(const VIVect3 &c, const VIVect3 &s) { *this -= c; *this *= s; *this += c; }

    float Magnitude() const;
    int Normalize();
    float NormalizeMagn();
    float Distance(const VIVect3 &v) const;
    void HPR(float h, float p, float r);
    void HPR(float *h, float *p, float *r) const;

    // componentwise minimum / maximum with v
    void Min(const VIVect3 &v) { x = v.x < x ? v.x : x; y = v.y < y ? v.y : y; z = v.z < z ? v.z : z; }
    void Max(const VIVect3 &v) { x = x > v.x ? x : v.x; y = y > v.y ? y : v.y; z = z > v.z ? z : v.z; }
};

// 2-D float vector (the same conventions as VIVect3).
class VIVect2 {
public:
    float x, y;

    VIVect2() { x = 0.0f; y = 0.0f; }
    VIVect2(float ax, float ay) { x = ax; y = ay; }
    VIVect2 &operator=(const VIVect2 &v) { x = v.x; y = v.y; return *this; }
    void Set(float ax, float ay) { x = ax; y = ay; }
    int Normalize();
    float Magnitude() const;
    float NormalizeMagn();
    float Distance(const VIVect2 &v) const;
    float DistanceSquared(const VIVect2 &v) const;

    float &operator[](int i) { return (&x)[i]; }
    const float &operator[](int i) const { return (&x)[i]; }

    VIVect2 operator+(const VIVect2 &v) const { return VIVect2(x + v.x, y + v.y); }
    VIVect2 operator-(const VIVect2 &v) const { return VIVect2(x - v.x, y - v.y); }
    VIVect2 operator*(float s) const { return VIVect2(x * s, y * s); }
    VIVect2 &operator+=(const VIVect2 &v) { x += v.x; y += v.y; return *this; }
    VIVect2 &operator-=(const VIVect2 &v) { x -= v.x; y -= v.y; return *this; }
    VIVect2 &operator*=(const VIVect2 &v) { x *= v.x; y *= v.y; return *this; }
    VIVect2 &operator*=(float s) { x *= s; y *= s; return *this; }

    // (v - c) * s + c: scaled about c
    void ScaleAbout(const VIVect2 &c, float s) { x = (x - c.x) * s + c.x; y = (y - c.y) * s + c.y; }
    void ScaleAbout(const VIVect2 &c, const VIVect2 &s) { *this -= c; *this *= s; *this += c; }

    void Min(const VIVect2 &v) { x = v.x < x ? v.x : x; y = v.y < y ? v.y : y; }
    void Max(const VIVect2 &v) { x = x > v.x ? x : v.x; y = y > v.y ? y : v.y; }
};

// 2-D integer vector.
class VIVect2I {
public:
    int x, y;

    VIVect2I() { x = 0; y = 0; }
    VIVect2I(int ax, int ay) { x = ax; y = ay; }
#if defined(VIVECT2I_COPY_SET) && !defined(FAYDARK_PC)             // viuiwindow_tick.cpp: through Set()
    VIVect2I(const VIVect2I &v) { Set(v.x, v.y); }
#elif defined(VIVECT2I_COPY) && !defined(FAYDARK_PC)
    VIVect2I(const VIVect2I &v) { x = v.x; y = v.y; }
#endif
    VIVect2I &operator=(const VIVect2I &v) { x = v.x; y = v.y; return *this; }
    void Set(int ax, int ay) { x = ax; y = ay; }

    int &operator[](int i) { return (&x)[i]; }
    const int &operator[](int i) const { return (&x)[i]; }

    VIVect2I operator+(const VIVect2I &v) const { return VIVect2I(x + v.x, y + v.y); }
    VIVect2I operator-(const VIVect2I &v) const { return VIVect2I(x - v.x, y - v.y); }
    VIVect2I &operator+=(const VIVect2I &v) { x += v.x; y += v.y; return *this; }
    VIVect2I &operator-=(const VIVect2I &v) { x -= v.x; y -= v.y; return *this; }
    VIVect2I &operator*=(const VIVect2I &v) { x *= v.x; y *= v.y; return *this; }

    void ScaleAbout(const VIVect2I &c, int s) { x = (x - c.x) * s + c.x; y = (y - c.y) * s + c.y; }
    void ScaleAbout(const VIVect2I &c, const VIVect2I &s) { *this -= c; *this *= s; *this += c; }

    void Min(const VIVect2I &v) { x = v.x < x ? v.x : x; y = v.y < y ? v.y : y; }
    void Max(const VIVect2I &v) { x = x > v.x ? x : v.x; y = y > v.y ? y : v.y; }
};

// A 2-D integer rectangle, corners inclusive.
class VIRect {
public:
#ifdef VIRECT_CTOR              // vinamesprite_defers.cpp
    VIRect() { min.Set(0, 0); max.Set(0, 0); }
#endif

    VIVect2I min;   // 0x00
    VIVect2I max;   // 0x08

    void Scale(int s);
    void Scale(const VIVect2I &s);
    void Union(const VIRect &b);
    void Union(const VIRect &a, const VIRect &b);
    int Intersect(const VIRect &a, const VIRect &b);
    int Contains(const VIVect2I &p) const;
    int Intersects(const VIRect &b) const;
    int Store(VIVect2I *corners) const;
    int DistanceSquared(const VIVect2I &p) const;
    void Bound(int first, const VIVect2I &p);
    VIVect2I Size() const;
    int Area();
    VIVect2I Center() const;
};

class VIMatrix33;

// A 2-D axis-aligned rectangle: min corner, max corner.
class VIBRect {
public:
    VIVect2 min;    // 0x00
    VIVect2 max;    // 0x08

    void Scale(float s);
    void Scale(const VIVect2 &s);
    void Union(const VIBRect &b);
    void Union(const VIBRect &a, const VIBRect &b);
    int Intersect(const VIBRect &a, const VIBRect &b);
    int Contains(const VIVect2 &p) const;
    int Intersects(const VIBRect &b) const;
    int Store(VIVect2 *corners) const;
    int Transform(const VIMatrix33 &m, VIVect2 *corners) const;
    float DistanceSquared(const VIVect2 &p) const;
    void Bound(int first, const VIVect2 &p);
    VIVect2 Size();
    VIVect2 Center() const;
};

class VIQuat;

VIVect3 operator*(const VIVect3 &v, const VIMatrix33 &m);   // row vector times matrix

class VIVect4D {
public:
    double x, y, z, w;

    VIVect4D() { x = 0.0; y = 0.0; z = 0.0; w = 0.0; }
    VIVect4D(double vx, double vy, double vz, double vw) { x = vx; y = vy; z = vz; w = vw; }
#if defined(VIVECT3D_OPERATORS) && !defined(FAYDARK_PC)
    VIVect4D(const VIVect4D &v) { x = v.x; y = v.y; z = v.z; w = v.w; }
#endif
    VIVect4D &operator=(const VIVect4D &v) { x = v.x; y = v.y; z = v.z; w = v.w; return *this; }
    VIVect4D &operator-=(const VIVect4D &v) { x -= v.x; y -= v.y; z -= v.z; w -= v.w; return *this; }
    int Normalize();
    double NormalizeMagn();
    double Magnitude() const;
    double Distance(const VIVect4D &v) const;
    double DistanceSquared(const VIVect4D &v) const;
    double &operator[](int i) { return (&x)[i]; }
    const double &operator[](int i) const { return (&x)[i]; }
};

class VIQuatD;
class VIVect3D;
class VIMatrix44D {
public:
    VIVect4D row[4];
    VIMatrix44D();
    VIMatrix44D(const VIMatrix44D &m);
    ~VIMatrix44D();
    VIMatrix44D &operator=(const VIMatrix44D &m);
    VIMatrix44D &operator=(const VIMatrix44 &m);
    void Transpose();
    void Transpose(const VIMatrix44D &m);
    void SwapRows(int i, int j);
    void Store(double *p) const;
    void Zero();
    void Identity();
    int Debug();
    void Translate(const VIVect3D &v);
    void Scale(double s);
    void Scale(const VIVect3D &s);
    void RotateX(double a);
    void RotateY(double a);
    void RotateZ(double a);
    void Rotate(const VIQuatD &q);
    void UnitRotate(const VIQuatD &q);
    void Transform(const VIVect3D &hpr, double s, const VIVect3D &t);
    void ConvertToEulerZXY(VIVect3D &v) const;
    void ConvertToEulerXYZ(VIVect3D &v) const;
    void ConvertTo(VIQuatD &q) const;
    void ConvertTo(VIQuatD &q, double &scale, VIVect3D &t) const;
    void ConvertTo(VIQuatD &q, VIVect3D &scale, VIVect3D &t) const;
    int Invert(const VIMatrix44D &m);
    void InvertAffine(const VIMatrix44D &m);
    void RotateHPR(const VIVect3D &v);
    void SubMatrixMul(const VIVect3D &v, VIVect3D &out) const;
    void SubMatrixBlendAccum(const VIVect3D &v, double w, VIVect3D &out) const;
    void BlendAccum(const VIVect4D &v, double w, VIVect4D &out) const;
    void BlendAccum(const VIVect3D &v, double w, VIVect4D &out) const;
    void Add(const VIMatrix44D &a, const VIMatrix44D &b);
    void Add(const VIMatrix44D &m, double s);
    void Mul(const VIMatrix44D &m, double s);
#ifdef VIVECT3D_OPERATORS
    void Mul(const VIMatrix44D &a, const VIMatrix44D &b);
    void Mul(const VIVect4D &v, VIVect4D &out) const;
    void Mul(const VIVect3D &v, VIVect4D &out) const;
    void Transform(const VIVect3D &hpr, const VIVect3D &s, const VIVect3D &t);
    void Transform(const VIQuatD &q, double s, const VIVect3D &t);
    void Transform(const VIQuatD &q, const VIVect3D &s, const VIVect3D &t);
#endif
};

// 4-component float vector (a matrix row).
class VIVect4 {
public:
    float x, y, z, w;

    VIVect4() { x = 0.0f; y = 0.0f; z = 0.0f; w = 0.0f; }
    VIVect4(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
#if defined(VIVECT4_COPY) && !defined(FAYDARK_PC)
    VIVect4(const VIVect4 &v) { x = v.x; y = v.y; z = v.z; w = v.w; }
#endif
    VIVect4 operator-(const VIVect4 &v) const { return VIVect4(x - v.x, y - v.y, z - v.z, w - v.w); }
    VIVect4 &operator=(const VIVect4 &v) { x = v.x; y = v.y; z = v.z; w = v.w; return *this; }
    VIVect4 &operator=(const VIVect4D &v);
    int Normalize();
#ifdef VIVECT4_PROJECT
    float NormalizeMagn();
#endif
    float Magnitude() const;
    float Distance(const VIVect4 &v) const;
    float DistanceSquared(const VIVect4 &v) const;

    float &operator[](int i) { return (&x)[i]; }
    const float &operator[](int i) const { return (&x)[i]; }

    void Add(const VIVect4 &a, const VIVect4 &b) { x = a.x + b.x; y = a.y + b.y; z = a.z + b.z; w = a.w + b.w; }
    void Add(const VIVect4 &a, float f) { x = a.x + f; y = a.y + f; z = a.z + f; w = a.w + f; }
#ifdef VIVECT4_PROJECT
    void Set(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
    VIVect4 &operator*=(float s) { x *= s; y *= s; z *= s; w *= s; return *this; }
#endif
};

// 4x4 matrix, row-major; the translation is row 3.
#ifdef VIMATRIX44_ASSIGN
extern "C" void sceVu0CopyMatrix(void *to, const void *from);
#endif
class VIMatrix44 {
public:
    VIVect4 row[4];     // 0x00

#ifdef VIMATRIX44_CTOR          // retail expands this constructor and Zero() in place
    VIMatrix44() { Zero(); }
#endif
#ifdef VIMATRIX44_COPY          // for structs with a matrix that are copied
    VIMatrix44(const VIMatrix44 &m);
#endif
#ifdef VIMATRIX44_ASSIGN        // retail expands this where a struct with a matrix is assigned
    VIMatrix44 &operator=(const VIMatrix44 &m) { sceVu0CopyMatrix(this, &m); return *this; }
#endif
    ~VIMatrix44();
    void Identity();
    void InvertAffine(const VIMatrix44 &m);
    int Invert(const VIMatrix44 &m);
#ifdef VIMATRIX44_CTOR
    void Zero()
    {
#ifdef FAYDARK_PC
        for (int i = 0; i < 4; i++)
            row[i] = VIVect4();
#else
        // the same five instructions as VIMatrix44::Zero, 0x010D07F8: VU0 code, which C++ has no words for
        asm volatile(".set noreorder\n\tvsub.xyzw $vf4, $vf0, $vf0\n\tsqc2 $vf4, 0x30(%0)\n\tsqc2 $vf4, 0x20(%0)\n\tsqc2 $vf4, 0x10(%0)\n\tsqc2 $vf4, 0x00(%0)\n\t.set reorder" : : "r"(this));
#endif
    }
#else
    void Zero();
#endif
    void Transpose();
    void Transpose(const VIMatrix44 &m);
    VIMatrix44 &operator=(const VIMatrix44D &m);
    void Translate(const VIVect3 &v);
    void Scale(float s);
    void Scale(const VIVect3 &s);
    void RotateX(float a);
    void RotateY(float a);
    void RotateZ(float a);
    void ConvertTo(VIQuat &q) const;
    void ConvertTo(VIQuat &q, VIVect3 &a, VIVect3 &b) const;
    void ConvertTo(VIQuat &q, float &f, VIVect3 &v) const;
    void ConvertTo(VIVect3 &hpr, VIVect3 &a, VIVect3 &b) const;
    void ConvertTo(VIVect3 &hpr, float &f, VIVect3 &v) const;
    void SwapRows(int i, int j);
    void Store(float *p) const;
    void StoreTranspose(float *p) const;
    int Debug();
    void Add(const VIMatrix44 &a, const VIMatrix44 &b);
    void Add(const VIMatrix44 &a, float f);
    void Mul(const VIMatrix44 &a, float f);
    void Mul(const VIMatrix44 &a, const VIMatrix44 &b);
    void Mul(const VIVect3 &v, VIVect3 &out) const;    // v transformed as a point
#ifdef VIVECT4_PROJECT
    void Mul(const VIVect4 &v, VIVect4 &out) const;
    void Mul(const VIVect4 &v, VIVect3 &out) const;
    void Mul(const VIVect3 &v, VIVect4 &out) const;
#endif
    void SubMatrixMul(const VIVect3 &v, VIVect3 &out) const;    // v transformed as a direction
    void BlendAccum(const VIVect4 &v, float f, VIVect4 &out) const;
    void BlendAccum(const VIVect3 &v, float f, VIVect4 &out) const;
    void Rotate(const VIQuat &q);
    void UnitRotate(const VIQuat &q);
    void RotateHPR(const VIVect3 &hpr);
    void SubMatrixBlendAccum(const VIVect3 &v, float f, VIVect3 &out) const;
    void ConvertToEulerZXY(VIVect3 &e) const;
    void Transform(const VIVect3 &hpr, float s, const VIVect3 &t);
    void Transform(const VIVect3 &hpr, const VIVect3 &s, const VIVect3 &t);
    void Transform(const VIQuat &q, float s, const VIVect3 &t);
    void Transform(const VIQuat &q, const VIVect3 &s, const VIVect3 &t);
    void ConvertToEulerXYZ(VIVect3 &e) const;
};

VIVect4 operator*(const VIVect4 &v, const VIMatrix44 &m);   // row vector times matrix
VIVect4 operator*(const VIVect3 &v, const VIMatrix44 &m);   // (x, y, z, 1) times matrix

// 3x3 matrix, row-major: the 2-D transform (the translation is row 2).
class VIMatrix33 {
public:
    VIVect3 row[3];     // 0x00

    VIMatrix33();
    VIMatrix33(const VIMatrix33 &m);
    ~VIMatrix33();
    VIMatrix33 &operator=(const VIMatrix33 &m);
    void Identity();
    void Zero();
    void Transpose();
    void Transpose(const VIMatrix33 &m);
    void Translate(const VIVect2 &v);
    void Scale(float s);
    void Scale(const VIVect2 &s);
    void Rotate(float a);
    void Transform(float a, float s, const VIVect2 &t);
    void Transform(float a, const VIVect2 &s, const VIVect2 &t);
    void Mul(const VIMatrix33 &a, const VIMatrix33 &b);
    void Mul(const VIMatrix33 &a, float f);
    int Invert(const VIMatrix33 &m);
    void Add(const VIMatrix33 &a, float f);
    void Add(const VIMatrix33 &a, const VIMatrix33 &b);
    void SwapRows(int i, int j);
    void Store(float *p) const;
    int Debug();
};

VIVect3 operator*(const VIVect3 &v, const VIMatrix33 &m);   // row vector times matrix
VIVect3 operator*(const VIVect2 &v, const VIMatrix33 &m);   // (x, y, 1) times matrix

// Quaternion.
class VIQuat {
public:
    float x, y, z, w;

    VIQuat() { x = 0.0f; y = 0.0f; z = 0.0f; w = 0.0f; }
    VIQuat(float qx, float qy, float qz, float qw) { x = qx; y = qy; z = qz; w = qw; }
#if defined(VIQUAT_COPY) && !defined(FAYDARK_PC)              // container_hsprite.cpp: like VIVECT3_COPY
    VIQuat(const VIQuat &q) { x = q.x; y = q.y; z = q.z; w = q.w; }
#endif
#ifdef VIQUAT_SET
    void Set(float qx, float qy, float qz, float qw) { x = qx; y = qy; z = qz; w = qw; }
#endif
    float &operator[](int i) { return (&x)[i]; }
    const float &operator[](int i) const { return (&x)[i]; }
    void ConvertTo(VIVect3 &hpr) const;
    void Conjugate(const VIQuat &q);
    void InvertUnit(const VIQuat &q);
    int Invert(const VIQuat &q);
    int Normalize();                    // 0 for the zero quaternion, which is left as it is
    void Mul(const VIQuat &a, const VIQuat &b);
    VIQuat operator*(const VIQuat &o) const;
    void ConvertFrom(const VIVect3 &hpr);
    void UnitRotate(const VIVect3 &v, VIVect3 &out) const;
    void Slerp(const VIQuat &a, const VIQuat &b, float t);
    void RotateX(float angle);
    void RotateY(float angle);
    void RotateZ(float angle);
};

// Double-precision vector.
class VIVect3D {
public:
    double x, y, z;
#ifdef VIVECT3D_OPERATORS       // as VIVect3 has them
    VIVect3D() { x = 0.0; y = 0.0; z = 0.0; }
    VIVect3D(double ax, double ay, double az) { x = ax; y = ay; z = az; }
#if defined(VIVECT3D_COPY) && !defined(FAYDARK_PC)
    VIVect3D(const VIVect3D &v) { x = v.x; y = v.y; z = v.z; }
#endif
    VIVect3D &operator=(const VIVect3D &v) { x = v.x; y = v.y; z = v.z; return *this; }
    void Set(double ax, double ay, double az) { x = ax; y = ay; z = az; }
    double &operator[](int i) { return (&x)[i]; }
    const double &operator[](int i) const { return (&x)[i]; }
    VIVect3D operator+(const VIVect3D &v) const { return VIVect3D(x + v.x, y + v.y, z + v.z); }
    VIVect3D operator-(const VIVect3D &v) const { return VIVect3D(x - v.x, y - v.y, z - v.z); }
    VIVect3D operator*(double s) const { return VIVect3D(x * s, y * s, z * s); }
    VIVect3D &operator+=(const VIVect3D &v) { x += v.x; y += v.y; z += v.z; return *this; }
    VIVect3D &operator-=(const VIVect3D &v) { x -= v.x; y -= v.y; z -= v.z; return *this; }
    VIVect3D &operator*=(double s) { x *= s; y *= s; z *= s; return *this; }
    // cross product
    VIVect3D operator^(const VIVect3D &v) const { return VIVect3D(y * v.z - z * v.y, -x * v.z + z * v.x, x * v.y - y * v.x); }
#endif
    int Normalize();
    double NormalizeMagn();
    double Magnitude() const;
    double Distance(const VIVect3D &v) const;
    double DistanceSquared(const VIVect3D &v) const;
    void HPR(double h, double p, double r);
    void HPR(double *h, double *p, double *r) const;
};

VIVect4D operator*(const VIVect3D &v, const VIMatrix44D &m);   // (x, y, z, 1) times matrix
VIVect4D operator*(const VIVect4D &v, const VIMatrix44D &m);   // row vector times matrix

// Double-precision quaternion.
class VIQuatD {
public:
    double x, y, z, w;
    VIQuatD() : x(0.0), y(0.0), z(0.0), w(0.0) {}
#ifdef VIVECT3D_OPERATORS
    double &operator[](int i) { return (&x)[i]; }
    const double &operator[](int i) const { return (&x)[i]; }
    void Set(double qx, double qy, double qz, double qw) { x = qx; y = qy; z = qz; w = qw; }
#endif
    VIQuatD(double qx, double qy, double qz, double qw) : x(qx), y(qy), z(qz), w(qw) {}
    void Conjugate(const VIQuatD &q);
    void Mul(const VIQuatD &a, const VIQuatD &b);
    VIQuatD operator*(const VIQuatD &q) const;
    void UnitRotate(const VIVect3D &v, VIVect3D &out) const;
    void ConvertTo(VIVect3D &v) const;
    void ConvertFrom(const VIVect3D &v);
    void Slerp(const VIQuatD &a, const VIQuatD &b, double t);
    void InvertUnit(const VIQuatD &q);
    int Invert(const VIQuatD &q);
    int Normalize();
    void RotateX(double angle);
    void RotateY(double angle);
    void RotateZ(double angle);
};

class VIPlaneD {
public:
    VIVect3D n;     // 0x00
    double d;       // 0x18
#ifdef VIVECT3D_OPERATORS
    VIVect3D Project(const VIVect3D &p) const;
    int RayIntersection(const VIVect3D &org, const VIVect3D &dir, double &t, VIVect3D &out) const;
    int operator()(const VIVect3D &a, const VIVect3D &b, const VIVect3D &c);
#endif
};

// A plane: n.p + d = 0.
class VIPlane {
public:
    VIVect3 n;      // 0x00
    float d;        // 0x0C

#ifdef VIPLANE_CTOR
    VIPlane() { n.Set(0.0f, 0.0f, 0.0f); d = 0.0f; }
#else
    VIPlane() { d = 0.0f; }
#endif
    VIVect3 Project(const VIVect3 &p) const;
    int RayIntersection(const VIVect3 &org, const VIVect3 &dir, float &t, VIVect3 &out) const;
    int LineIntersection(const VIVect3 &a, const VIVect3 &b, float &t, VIVect3 &out) const;
    int operator()(const VIVect3 &a, const VIVect3 &b, const VIVect3 &c);
    VIPlane &operator=(const VIPlaneD &p);
};

class VISphere {
public:
    VIVect3 c;      // 0x00
    float r;        // 0x0C

#ifdef VISPHERE_CTOR
    VISphere() { c.Set(0.0f, 0.0f, 0.0f); r = 0.0f; }
#else
    VISphere() { r = 0.0f; }
#endif
#ifdef VISPHERE_CENTER
    VISphere(const VIVect3 &center, float radius) { c = center; r = radius; }
#endif
    int Init(const class VIBBox &box);
#ifdef VISPHERE_POINTS
    int Init(const VIVect3 &a, const VIVect3 &b, const VIVect3 &c);
#endif
    int PointInSolid(const VIVect3 &p) const;
};

// An axis-aligned box: min corner, max corner.
class VIBBox {
public:
    VIVect3 min;    // 0x00
    VIVect3 max;    // 0x0C

    VIBBox() { min.Set(0.0f, 0.0f, 0.0f); max.Set(0.0f, 0.0f, 0.0f); }
#if defined(VIBBOX_COPY) && !defined(FAYDARK_PC)              // viparticleemitter_create.cpp
    VIBBox(const VIBBox &b) { min = b.min; max = b.max; }
#endif
#ifdef VIBBOX_CORNERS
    VIBBox(const VIVect3 &a, const VIVect3 &b) { min = a; max = b; }
#endif
    void Scale(float s);
    void Scale(const VIVect3 &s);
    void Union(const VIBBox &b);
    void Union(const VIBBox &a, const VIBBox &b);
    int Intersect(const VIBBox &a, const VIBBox &b);
    int Contains(const VIVect3 &p) const;
    int Intersects(const VIBBox &b) const;
    int Intersects(const VIVect3 &p, const VIVect3 &q) const;
    int Intersects(const VISphere &s) const;
    int CullIntersect(const VISphere &s) const;
    int Store(VIVect3 *corners) const;
    int StoreOutward(VIPlane *planes) const;
    int StoreInward(VIPlane *planes) const;
    int Transform(const VIMatrix44 &m, VIVect3 *corners) const;
    int Transform(const VIMatrix44 &m, VIBBox &out) const;
    VIVect3 Size() const;
    VIVect3 Center() const;
    float DistanceSquared(const VIVect3 &p) const;
    int Init(int n, VIVect3 *points);
    void Bound(int first, const VIVect3 &p);
};

#endif
