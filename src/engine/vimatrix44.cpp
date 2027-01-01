// srs/VIMatrix44: the 4x4 matrix's FPU code (the VU0 code is srs/VIMatrix44_2 and a few methods here,
// all assembly in the original).
#include "vimath.h"
#include "vivect4_vu0.h"

void VIMatrix44::Transpose()
{
    for (int i = 0; i < 4; i++)
        for (int j = i; j < 4; j++) {
            float t = row[i][j];
            row[i][j] = row[j][i];
            row[j][i] = t;
        }
}

VIMatrix44 &VIMatrix44::operator=(const VIMatrix44D &m)
{
    row[0] = m.row[0];
    row[1] = m.row[1];
    row[2] = m.row[2];
    row[3] = m.row[3];
    return *this;
}

VIMatrix44::~VIMatrix44()
{
}

void VIMatrix44::Translate(const VIVect3 &v)
{
    Identity();
    row[3].x = v.x;
    row[3].y = v.y;
    row[3].z = v.z;
}

void VIMatrix44::Scale(float s)
{
    Identity();
    row[0].x = s;
    row[1].y = s;
    row[2].z = s;
}

void VIMatrix44::Scale(const VIVect3 &s)
{
    Identity();
    row[0].x = s.x;
    row[1].y = s.y;
    row[2].z = s.z;
}

void VIMatrix44::RotateX(float a)
{
    float s = sinf(a);
    float c = cosf(a);
    Identity();
    row[1].y = c;
    row[2].z = c;
    row[1].z = s;
    row[2].y = -s;
}

void VIMatrix44::RotateY(float a)
{
    float s = sinf(a);
    float c = cosf(a);
    Identity();
    row[0].x = c;
    row[2].z = c;
    row[2].x = s;
    row[0].z = -s;
}

void VIMatrix44::RotateZ(float a)
{
    float s = sinf(a);
    float c = cosf(a);
    Identity();
    row[0].x = c;
    row[1].y = c;
    row[0].y = s;
    row[1].x = -s;
}

void VIMatrix44::ConvertTo(VIVect3 &hpr, VIVect3 &a, VIVect3 &b) const
{
    VIQuat q;
    ConvertTo(q, a, b);
    q.ConvertTo(hpr);
}

void VIMatrix44::ConvertTo(VIVect3 &hpr, float &f, VIVect3 &v) const
{
    VIQuat q;
    ConvertTo(q, f, v);
    q.ConvertTo(hpr);
}

void VIMatrix44::Transpose(const VIMatrix44 &m)
{
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            row[j][i] = m.row[i][j];
}

void VIMatrix44::SwapRows(int i, int j)
{
    VIVect4 t;
    t = row[i];
    row[i] = row[j];
    row[j] = t;
}

void VIMatrix44::Store(float *p) const
{
    const VIVect4 *r = row;
    for (int i = 0; i < 4; i++, r++) {
        *p++ = r->x;
        *p++ = r->y;
        *p++ = r->z;
        *p++ = r->w;
    }
}

int VIMatrix44::Debug()
{
    return 0;
}

void VIMatrix44::Add(const VIMatrix44 &a, const VIMatrix44 &b)
{
    row[0].Add(a.row[0], b.row[0]);
    row[1].Add(a.row[1], b.row[1]);
    row[2].Add(a.row[2], b.row[2]);
    row[3].Add(a.row[3], b.row[3]);
}

void VIMatrix44::Add(const VIMatrix44 &a, float f)
{
    row[0].Add(a.row[0], f);
    row[1].Add(a.row[1], f);
    row[2].Add(a.row[2], f);
    row[3].Add(a.row[3], f);
}

void VIMatrix44::StoreTranspose(float *p) const
{
    *p++ = row[0].x;
    *p++ = row[1].x;
    *p++ = row[2].x;
    *p++ = row[3].x;
    *p++ = row[0].y;
    *p++ = row[1].y;
    *p++ = row[2].y;
    *p++ = row[3].y;
    *p++ = row[0].z;
    *p++ = row[1].z;
    *p++ = row[2].z;
    *p++ = row[3].z;
    *p++ = row[0].w;
    *p++ = row[1].w;
    *p++ = row[2].w;
    *p++ = row[3].w;
}

// Rotation by heading (y axis), pitch (x) and roll (z).
void VIMatrix44::RotateHPR(const VIVect3 &hpr)
{
    float sh = sinf(hpr[0]), ch = cosf(hpr[0]);
    float sp = sinf(hpr[1]), cp = cosf(hpr[1]);
    float sr = sinf(hpr[2]), cr = cosf(hpr[2]);
    float srsp = sr * sp, crsp = cr * sp;

    row[0][0] = cr * ch + srsp * sh;  row[0][1] = sr * cp; row[0][2] = -cr * sh + srsp * ch; row[0][3] = 0.0f;
    row[1][0] = -sr * ch + crsp * sh; row[1][1] = cr * cp; row[1][2] = sr * sh + crsp * ch;  row[1][3] = 0.0f;
    row[2][0] = cp * sh;              row[2][1] = -sp;     row[2][2] = cp * ch;              row[2][3] = 0.0f;
    row[3][0] = 0.0f;                 row[3][1] = 0.0f;    row[3][2] = 0.0f;                 row[3][3] = 1.0f;
}

// out += (v rotated by the upper 3x3) * f
void VIMatrix44::SubMatrixBlendAccum(const VIVect3 &v, float f, VIVect3 &out) const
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

// Euler angles, Z then X then Y.
void VIMatrix44::ConvertToEulerZXY(VIVect3 &e) const
{
    float cx = sqrtf(row[2][2] * row[2][2] + row[2][0] * row[2][0]);
    if (cx > 0.0f) {
        e.z = atan2f(row[0][1], row[1][1]);
        e.y = atan2f(-row[2][1], cx);
        e.x = atan2f(row[2][0], row[2][2]);
    } else {
        e.z = atan2f(-row[1][0], row[0][0]);
        e.y = atan2f(-row[2][1], cx);
        e.x = 0.0f;
    }
}

// Euler angles, X then Y then Z.
void VIMatrix44::ConvertToEulerXYZ(VIVect3 &e) const
{
    float cy = sqrtf(row[0][0] * row[0][0] + row[0][1] * row[0][1]);
    if (cy > 0.0f) {
        e.z = atan2f(row[1][2], row[2][2]);
        e.y = atan2f(-row[0][2], cy);
        e.x = atan2f(row[0][1], row[0][0]);
    } else {
        e.z = atan2f(-row[2][1], row[1][1]);
        e.y = atan2f(-row[0][2], cy);
        e.x = 0.0f;
    }
}

// RotateHPR, uniform scale s, then translation t.
void VIMatrix44::Transform(const VIVect3 &hpr, float s, const VIVect3 &t)
{
    float sh = sinf(hpr[0]), ch = cosf(hpr[0]);
    float sp = sinf(hpr[1]), cp = cosf(hpr[1]);
    float sr = sinf(hpr[2]), cr = cosf(hpr[2]);
    float srsp = sr * sp, crsp = cr * sp;

    row[0][0] = (cr * ch + srsp * sh) * s;  row[0][1] = sr * cp * s; row[0][2] = (-cr * sh + srsp * ch) * s; row[0][3] = 0.0f;
    row[1][0] = (-sr * ch + crsp * sh) * s; row[1][1] = cr * cp * s; row[1][2] = (sr * sh + crsp * ch) * s;  row[1][3] = 0.0f;
    row[2][0] = cp * sh * s;                row[2][1] = -sp * s;     row[2][2] = cp * ch * s;                row[2][3] = 0.0f;
    row[3][0] = t[0];                       row[3][1] = t[1];        row[3][2] = t[2];                       row[3][3] = 1.0f;
}

// RotateHPR, scale s per axis, then translation t.
void VIMatrix44::Transform(const VIVect3 &hpr, const VIVect3 &s, const VIVect3 &t)
{
    float sh = sinf(hpr[0]), ch = cosf(hpr[0]);
    float sp = sinf(hpr[1]), cp = cosf(hpr[1]);
    float sr = sinf(hpr[2]), cr = cosf(hpr[2]);
    float srsp = sr * sp, crsp = cr * sp;

    row[0][0] = (cr * ch + srsp * sh) * s[0];  row[0][1] = sr * cp * s[0]; row[0][2] = (-cr * sh + srsp * ch) * s[0]; row[0][3] = 0.0f;
    row[1][0] = (-sr * ch + crsp * sh) * s[1]; row[1][1] = cr * cp * s[1]; row[1][2] = (sr * sh + crsp * ch) * s[1];  row[1][3] = 0.0f;
    row[2][0] = cp * sh * s[2];                row[2][1] = -sp * s[2];     row[2][2] = cp * ch * s[2];                row[2][3] = 0.0f;
    row[3][0] = t[0];                          row[3][1] = t[1];           row[3][2] = t[2];                          row[3][3] = 1.0f;
}

// The rotation as a quaternion (Shoemake's method: from the trace, or from the largest diagonal element).
void VIMatrix44::ConvertTo(VIQuat &q) const
{
    int nxt[3] = { 1, 2, 0 };
    float tr = row[0][0] + row[1][1] + row[2][2];
    float s;
    if (tr > 0.0f) {
        s = sqrtf(tr + 1.0f);
        q.w = s * 0.5f;
        s = 0.5f / s;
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
        s = sqrtf((row[i][i] - (row[j][j] + row[k][k])) + 1.0f);
        q[i] = s * 0.5f;
        if (s != 0.0f)
            s = 0.5f / s;
        q.w = (row[j][k] - row[k][j]) * s;
        q[j] = (row[i][j] + row[j][i]) * s;
        q[k] = (row[i][k] + row[k][i]) * s;
    }
}

// The rotation as a quaternion with the uniform scale (row 0's length) and the translation.
void VIMatrix44::ConvertTo(VIQuat &q, float &scale, VIVect3 &t) const
{
    int nxt[3] = { 1, 2, 0 };
    float inv = 1.0f;
    float s;

    t[0] = row[3][0];
    t[1] = row[3][1];
    t[2] = row[3][2];
    scale = row[0][0] * row[0][0] + row[0][1] * row[0][1] + row[0][2] * row[0][2];
    if (scale > 0.0f) {
        scale = scale * (1.0f / sqrtf(scale));
        inv = 1.0f / scale;
    }
    float tr = (row[0][0] + row[1][1] + row[2][2]) * inv;
    if (tr > 0.0f) {
        s = sqrtf(tr + 1.0f);
        q.w = s * 0.5f;
        s = 0.5f / s;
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
        s = sqrtf((row[i][i] - (row[j][j] + row[k][k])) * inv + 1.0f);
        q[i] = s * 0.5f;
        if (s != 0.0f)
            s = 0.5f / s;
        q.w = (row[j][k] - row[k][j]) * s * inv;
        q[j] = (row[i][j] + row[j][i]) * s * inv;
        q[k] = (row[i][k] + row[k][i]) * s * inv;
    }
}

// The rotation as a quaternion with the scale of each axis (each row's length) and the translation.
void VIMatrix44::ConvertTo(VIQuat &q, VIVect3 &scale, VIVect3 &t) const
{
    int nxt[3] = { 1, 2, 0 };
    VIVect3 inv;
    float s;
    int i;

    t[0] = row[3][0];
    t[1] = row[3][1];
    t[2] = row[3][2];
    inv.Set(1.0f, 1.0f, 1.0f);
    for (i = 0; i < 3; i++) {
        scale[i] = row[i][0] * row[i][0] + row[i][1] * row[i][1] + row[i][2] * row[i][2];
        if (scale[i] > 0.0f) {
            scale[i] = scale[i] * (1.0f / sqrtf(scale[i]));
            inv[i] = 1.0f / scale[i];
        }
    }
    float tr = row[0][0] * inv[0] + row[1][1] * inv[1] + row[2][2] * inv[2];
    if (tr > 0.0f) {
        s = sqrtf(tr + 1.0f);
        q.w = s * 0.5f;
        s = 0.5f / s;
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
        s = sqrtf((row[i][i] * inv[i] - (row[j][j] * inv[j] + row[k][k] * inv[k])) + 1.0f);
        q[i] = s * 0.5f;
        if (s != 0.0f)
            s = 0.5f / s;
        q.w = (row[j][k] * inv[j] - row[k][j] * inv[k]) * s;
        q[j] = (row[i][j] * inv[i] + row[j][i] * inv[j]) * s;
        q[k] = (row[i][k] * inv[i] + row[k][i] * inv[k]) * s;
    }
}

// Rotation by a unit quaternion, uniform scale s, then translation t.
void VIMatrix44::Transform(const VIQuat &q, float s, const VIVect3 &t)
{
    float x2 = 2.0f * q.x;
    float y2 = 2.0f * q.y;
    float z2 = 2.0f * q.z;
    float w2 = 2.0f * q.w;
    float xx = x2 * q.x;
    float yy = y2 * q.y;
    float zz = z2 * q.z;
    float xy = x2 * q.y;
    float xz = x2 * q.z;
    float yz = y2 * q.z;
    float wx = w2 * q.x;
    float wy = w2 * q.y;
    float wz = w2 * q.z;

    row[0][0] = (1.0f - (yy + zz)) * s; row[0][1] = (xy + wz) * s;          row[0][2] = (xz - wy) * s;          row[0][3] = 0.0f;
    row[1][0] = (xy - wz) * s;          row[1][1] = (1.0f - (xx + zz)) * s; row[1][2] = (yz + wx) * s;          row[1][3] = 0.0f;
    float m21 = yz - wx;
    row[2][0] = (xz + wy) * s;          row[2][1] = m21 * s;                   row[2][2] = (1.0f - (xx + yy)) * s; row[2][3] = 0.0f;
    row[3][0] = t[0];                    row[3][1] = t[1];                    row[3][2] = t[2];                    row[3][3] = 1.0f;
}

// Rotation by a unit quaternion, scale s per axis, then translation t.
void VIMatrix44::Transform(const VIQuat &q, const VIVect3 &s, const VIVect3 &t)
{
    float x2 = 2.0f * q.x, y2 = 2.0f * q.y, w2 = 2.0f * q.w, z2 = 2.0f * q.z;
    float xx = x2 * q.x, yy = y2 * q.y, zz = z2 * q.z;
    float xy = x2 * q.y, xz = x2 * q.z, yz = y2 * q.z;
    float wx = w2 * q.x, wy = w2 * q.y, wz = w2 * q.z;

    row[0][0] = (1.0f - (yy + zz)) * s[0]; row[0][1] = (xy + wz) * s[0];          row[0][2] = (xz - wy) * s[0];          row[0][3] = 0.0f;
    row[1][0] = (xy - wz) * s[1];          row[1][1] = (1.0f - (xx + zz)) * s[1]; row[1][2] = (yz + wx) * s[1];          row[1][3] = 0.0f;
    row[2][0] = (xz + wy) * s[2];          row[2][1] = (yz - wx) * s[2];          row[2][2] = (1.0f - (xx + yy)) * s[2]; row[2][3] = 0.0f;
    row[3][0] = t[0];                      row[3][1] = t[1];                      row[3][2] = t[2];                      row[3][3] = 1.0f;
}

void VIMatrix44::UnitRotate(const VIQuat &q)
{
    float x2 = 2.0f * q.x;
    float y2 = 2.0f * q.y;
    float z2 = 2.0f * q.z;
    float w2 = 2.0f * q.w;
    float xx = x2 * q.x;
    float zz = z2 * q.z;
    float wy = w2 * q.y;
    float xy = x2 * q.y;
    float yy = y2 * q.y;
    float xz = x2 * q.z;
    float yz = y2 * q.z;
    float wx = w2 * q.x;
    float wz = w2 * q.z;
    row[0][0] = 1.0f - (yy + zz);
    row[0][1] = xy + wz;
    row[0][2] = xz - wy;
    row[0][3] = 0.0f;
    row[1][0] = xy - wz;
    row[1][1] = 1.0f - (xx + zz);
    row[1][2] = yz + wx;
    row[1][3] = 0.0f;
    row[2][1] = yz - wx;
    row[2][2] = 1.0f - (xx + yy);
    row[2][3] = 0.0f;
    row[2][0] = xz + wy;
    row[3][0] = 0.0f;
    row[3][1] = 0.0f;
    row[3][2] = 0.0f;
    row[3][3] = 1.0f;
}

// The rotation of any quaternion (scaled by 2 / its squared norm).
void VIMatrix44::Rotate(const VIQuat &q)
{
    float s = 2.0f / (q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z);
    float xs = q.x *s, ys = q.y *s, zs = q.z *s;
    float xx = q.x *xs, yy = q.y *ys, zz = q.z *zs;
    float xy = q.x *ys, xz = q.x *zs, yz = q.y *zs;
    float wx = q.w *xs, wy = q.w *ys, wz = q.w *zs;

    row[0][0] = 1.0f - (yy + zz); row[0][1] = xy + wz;          row[0][2] = xz - wy;          row[0][3] = 0.0f;
    row[1][0] = xy - wz;          row[1][1] = 1.0f - (xx + zz); row[1][2] = yz + wx;          row[1][3] = 0.0f;
    row[2][1] = yz - wx;          row[2][2] = 1.0f - (xx + yy); row[2][3] = 0.0f;             row[2][0] = xz + wy;
    row[3][0] = 0.0f;             row[3][1] = 0.0f;             row[3][2] = 0.0f;             row[3][3] = 1.0f;
}

void VIMatrix44::Mul(const VIMatrix44 &a, float f)
{
    ScaleVector(row[0], a.row[0], f);
    ScaleVector(row[1], a.row[1], f);
    ScaleVector(row[2], a.row[2], f);
    ScaleVector(row[3], a.row[3], f);
}

// out += v * this, scaled by f
void VIMatrix44::BlendAccum(const VIVect4 &v, float f, VIVect4 &out) const
{
    AddScaledVector(out, row[0], v.x * f);
    AddScaledVector(out, row[1], v.y * f);
    AddScaledVector(out, row[2], v.z * f);
    AddScaledVector(out, row[3], v.w * f);
}

// out += (v, 1) * this, scaled by f
void VIMatrix44::BlendAccum(const VIVect3 &v, float f, VIVect4 &out) const
{
    AddScaledVector(out, row[0], v.x * f);
    AddScaledVector(out, row[1], v.y * f);
    AddScaledVector(out, row[2], v.z * f);
    AddScaledVector(out, row[3], f);
}
