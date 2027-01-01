// VIMatrix44: the functions that use the vector unit VU0. Each block holds only its instructions, which C++ has no words for.
#define VIVECT4_PROJECT
#define VIVECT4_COPY
#define VIMATRIX44_COPY
#include "vimath.h"
#include "vivect4_vu0.h"

extern "C" float fabsf(float);

typedef float sceVu0FVECTOR[4] __attribute__((aligned(16)));
extern "C" void sceVu0ApplyMatrix(sceVu0FVECTOR out, const VIMatrix44 &m, sceVu0FVECTOR v);

// 0x010D07A0
VIMatrix44::VIMatrix44(const VIMatrix44 &m)
{
#ifdef FAYDARK_PC
    for (int i = 0; i < 4; i++)
        row[i] = m.row[i];
#else
    asm volatile(
        ".set noreorder\n\t"
        "lq $6, 0x0(%1)\n\t"
        "lq $7, 0x10(%1)\n\t"
        "lq $8, 0x20(%1)\n\t"
        "lq $9, 0x30(%1)\n\t"
        "sq $6, 0x0(%0)\n\t"
        "sq $7, 0x10(%0)\n\t"
        "sq $8, 0x20(%0)\n\t"
        "sq $9, 0x30(%0)\n\t"
        ".set reorder"
        : : "r"(this), "r"(&m) : "$6", "$7", "$8", "$9", "memory");
#endif
}

// 0x010D07F8
void VIMatrix44::Zero()
{
#ifdef FAYDARK_PC
    for (int i = 0; i < 4; i++)
        row[i].Set(0.0f, 0.0f, 0.0f, 0.0f);
#else
    asm volatile(
        ".set noreorder\n\t"
        "vsub.xyzw $vf4, $vf0, $vf0\n\t"
        "sqc2 $vf4, 0x30(%0)\n\t"
        "sqc2 $vf4, 0x20(%0)\n\t"
        "sqc2 $vf4, 0x10(%0)\n\t"
        "sqc2 $vf4, 0x0(%0)\n\t"
        ".set reorder"
        : : "r"(this) : "memory");
#endif
}

// 0x010D0818
void VIMatrix44::Identity()
{
#ifdef FAYDARK_PC
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            row[i][j] = i == j ? 1.0f : 0.0f;
#else
    asm volatile(
        ".set noreorder\n\t"
        "vsub.xyzw $vf4, $vf0, $vf0\n\t"
        "vadd.w $vf4, $vf4, $vf0\n\t"
        "vmr32.xyzw $vf5, $vf4\n\t"
        "vmr32.xyzw $vf6, $vf5\n\t"
        "vmr32.xyzw $vf7, $vf6\n\t"
        "sqc2 $vf4, 0x30(%0)\n\t"
        "sqc2 $vf5, 0x20(%0)\n\t"
        "sqc2 $vf6, 0x10(%0)\n\t"
        "sqc2 $vf7, 0x00(%0)\n\t"
        ".set reorder"
        : : "r"(this) : "memory");
#endif
}

// Gauss-Jordan elimination with partial pivoting; -1 for a singular matrix. 0x010D0558
int VIMatrix44::Invert(const VIMatrix44 &m)
{
    VIMatrix44 a(m);
    Identity();
    for (int i = 0; i < 4; i++) {
        float pivot = a.row[i][i];
        float largest = fabsf(pivot);
        int best = i;
        int j;
        for (j = i + 1; j < 4; j++) {
            float size = fabsf(a.row[j][i]);
            if (largest < size) {
                largest = size;
                pivot = a.row[j][i];
                best = j;
            }
        }
        if (pivot == 0.0f)
            return -1;
        a.SwapRows(i, best);
        SwapRows(i, best);
        float scale = 1.0f / pivot;
        ScaleVector(a.row[i], a.row[i], scale);
        ScaleVector(row[i], row[i], scale);
        j = 0;
        do {
            if (j != i) {
                float f = -a.row[j][i];
                AddScaledVector(a.row[j], a.row[i], f);
                AddScaledVector(row[j], row[i], f);
            }
            j++;
        } while (j < 4);
    }
    return 0;
}

// a, then b. 0x010D0848
void VIMatrix44::Mul(const VIMatrix44 &a, const VIMatrix44 &b)
{
#ifdef FAYDARK_PC
    VIVect4 result[4];                      // this may be a or b
    for (int i = 0; i < 4; i++)
        TransformVector(result[i], b, a.row[i]);
    for (int i = 0; i < 4; i++)
        row[i] = result[i];
#else
    asm volatile(
        ".set noreorder\n\t"
        "lqc2 $vf8, 0x0(%1)\n\t"
        "lqc2 $vf4, 0x0(%2)\n\t"
        "lqc2 $vf5, 0x10(%2)\n\t"
        "lqc2 $vf6, 0x20(%2)\n\t"
        "lqc2 $vf7, 0x30(%2)\n\t"
        "lqc2 $vf9, 0x10(%1)\n\t"
        "vmulax.xyzw ACC, $vf4, $vf8x\n\t"
        "vmadday.xyzw ACC, $vf5, $vf8y\n\t"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n\t"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n\t"
        "lqc2 $vf10, 0x20(%1)\n\t"
        "vmulax.xyzw ACC, $vf4, $vf9x\n\t"
        "vmadday.xyzw ACC, $vf5, $vf9y\n\t"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n\t"
        "vmaddw.xyzw $vf13, $vf7, $vf9w\n\t"
        "sqc2 $vf12, 0x0(%0)\n\t"
        "lqc2 $vf11, 0x30(%1)\n\t"
        "vmulax.xyzw ACC, $vf4, $vf10x\n\t"
        "vmadday.xyzw ACC, $vf5, $vf10y\n\t"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n\t"
        "vmaddw.xyzw $vf14, $vf7, $vf10w\n\t"
        "sqc2 $vf13, 0x10(%0)\n\t"
        "vmulax.xyzw ACC, $vf4, $vf11x\n\t"
        "vmadday.xyzw ACC, $vf5, $vf11y\n\t"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n\t"
        "vmaddw.xyzw $vf15, $vf7, $vf11w\n\t"
        "sqc2 $vf14, 0x20(%0)\n\t"
        "sqc2 $vf15, 0x30(%0)\n\t"
        ".set reorder"
        : : "r"(this), "r"(&a), "r"(&b) : "memory");
#endif
}

// 0x010D08C0; in place in the four below and in operator*
void VIMatrix44::Mul(const VIVect4 &v, VIVect4 &out) const
{
#ifdef FAYDARK_PC
    TransformVector(out, *this, v);
#else
    asm volatile(
        ".set noreorder\n\t"
        "lqc2 $vf4, 0x0(%0)\n\t"
        "lqc2 $vf5, 0x10(%0)\n\t"
        "lqc2 $vf6, 0x20(%0)\n\t"
        "lqc2 $vf7, 0x30(%0)\n\t"
        "lqc2 $vf8, 0x0(%1)\n\t"
        "vmulax.xyzw ACC, $vf4, $vf8x\n\t"
        "vmadday.xyzw ACC, $vf5, $vf8y\n\t"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n\t"
        "vmaddw.xyzw $vf9, $vf7, $vf8w\n\t"
        "sqc2 $vf9, 0x0(%2)\n\t"
        ".set reorder"
        : : "r"(this), "r"(&v), "r"(&out) : "memory");
#endif
}

void VIMatrix44::Mul(const VIVect4 &v, VIVect3 &out) const
{
    VIVect4 result;
    Mul(v, result);
    out.Set(result.x, result.y, result.z);
}

void VIMatrix44::Mul(const VIVect3 &v, VIVect4 &out) const
{
    VIVect4 point(v.x, v.y, v.z, 1.0f);
    Mul(point, out);
}

void VIMatrix44::Mul(const VIVect3 &v, VIVect3 &out) const
{
    VIVect4 point(v.x, v.y, v.z, 1.0f);
    VIVect4 result;
    Mul(point, result);
    out.Set(result.x, result.y, result.z);
}

void VIMatrix44::SubMatrixMul(const VIVect3 &v, VIVect3 &out) const
{
    VIVect4 way(v.x, v.y, v.z, 0.0f);
    VIVect4 result;
    Mul(way, result);
    out.Set(result.x, result.y, result.z);
}

// m has no projection. 0x010D0AB0
void VIMatrix44::InvertAffine(const VIMatrix44 &m)
{
#ifdef FAYDARK_PC
    const VIVect3 a(m.row[0].x, m.row[0].y, m.row[0].z), b(m.row[1].x, m.row[1].y, m.row[1].z), c(m.row[2].x, m.row[2].y, m.row[2].z);
    const VIVect3 t(m.row[3].x, m.row[3].y, m.row[3].z);
    const VIVect3 bc(b.y * c.z - c.y * b.z, b.z * c.x - c.z * b.x, b.x * c.y - c.x * b.y);
    const VIVect3 ac(a.y * c.z - c.y * a.z, a.z * c.x - c.z * a.x, a.x * c.y - c.x * a.y);
    const VIVect3 ab(a.y * b.z - b.y * a.z, a.z * b.x - b.z * a.x, a.x * b.y - b.x * a.y);
    const float scale = 1.0f / (a.x * bc.x + a.y * bc.y + a.z * bc.z);
    for (int i = 0; i < 3; i++)
        row[i].Set(bc[i] * scale, -ac[i] * scale, ab[i] * scale, 0.0f);
    for (int j = 0; j < 3; j++)
        row[3][j] = 0.0f - row[0][j] * t.x - row[1][j] * t.y - row[2][j] * t.z;
    row[3].w = 1.0f;
#else
    asm volatile(
        ".set noreorder\n\t"
        "lqc2 $vf4, 0x0(%1)\n\t"
        "lqc2 $vf5, 0x10(%1)\n\t"
        "lqc2 $vf6, 0x20(%1)\n\t"
        "lqc2 $vf7, 0x30(%1)\n\t"
        "vopmula.xyz ACC, $vf5, $vf6\n\t"
        "vopmsub.xyz $vf8, $vf6, $vf5\n\t"
        "vopmula.xyz ACC, $vf4, $vf6\n\t"
        "vopmsub.xyz $vf9, $vf6, $vf4\n\t"
        "vopmula.xyz ACC, $vf4, $vf5\n\t"
        "vopmsub.xyz $vf10, $vf5, $vf4\n\t"
        "vmul.xyz $vf11, $vf4, $vf8\n\t"
        "vaddx.x $vf14, $vf0, $vf8x\n\t"
        "vsubx.y $vf14, $vf0, $vf9x\n\t"
        "vaddx.z $vf14, $vf0, $vf10x\n\t"
        "vmulax.w ACC, $vf0, $vf11x\n\t"
        "vmadday.w ACC, $vf0, $vf11y\n\t"
        "vmaddz.w $vf12, $vf0, $vf11z\n\t"
        "vaddy.x $vf15, $vf0, $vf8y\n\t"
        "vsuby.y $vf15, $vf0, $vf9y\n\t"
        "vaddy.z $vf15, $vf0, $vf10y\n\t"
        "vdiv Q, $vf0w, $vf12w\n\t"
        "vaddz.x $vf16, $vf0, $vf8z\n\t"
        "vsubz.y $vf16, $vf0, $vf9z\n\t"
        "vaddz.z $vf16, $vf0, $vf10z\n\t"
        "vmulx.w $vf14, $vf0, $vf0x\n\t"
        "vmulx.w $vf15, $vf0, $vf0x\n\t"
        "vmulx.w $vf16, $vf0, $vf0x\n\t"
        "vmulw.w $vf17, $vf0, $vf0w\n\t"
        "vmulq.xyz $vf14, $vf14, Q\n\t"
        "vmulq.xyz $vf15, $vf15, Q\n\t"
        "vmulq.xyz $vf16, $vf16, Q\n\t"
        "vmulax.xyz ACC, $vf0, $vf0x\n\t"
        "vmsubax.xyz ACC, $vf14, $vf7x\n\t"
        "vmsubay.xyz ACC, $vf15, $vf7y\n\t"
        "vmsubz.xyz $vf17, $vf16, $vf7z\n\t"
        "sqc2 $vf14, 0x0(%0)\n\t"
        "sqc2 $vf15, 0x10(%0)\n\t"
        "sqc2 $vf16, 0x20(%0)\n\t"
        "sqc2 $vf17, 0x30(%0)\n\t"
        ".set reorder"
        : : "r"(this), "r"(&m) : "memory");
#endif
}

VIVect4 operator*(const VIVect4 &v, const VIMatrix44 &m)
{
    VIVect4 result;
    m.Mul(v, result);
    return result;
}

VIVect4 operator*(const VIVect3 &v, const VIMatrix44 &m)
{
    sceVu0FVECTOR point = { v.x, v.y, v.z, 1.0f };
    sceVu0FVECTOR result;
    sceVu0ApplyMatrix(result, m, point);
    return VIVect4(result[0], result[1], result[2], result[3]);
}
