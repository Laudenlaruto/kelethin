// VIVect4's scale helpers, the VU0 blocks of libvu0. They are inline assembly in the original: mfc1 $8 stands inside the block in every copy.
// Include it behind vimath.h.
#ifndef VIVECT4_VU0_H
#define VIVECT4_VU0_H

// sceVu0ScaleVector's instructions: out = v * f
static inline void ScaleVector(VIVect4 &out, const VIVect4 &v, float f)
{
#ifdef FAYDARK_PC
    for (int i = 0; i < 4; i++)
        out[i] = v[i] * f;
#else
    asm volatile(
        ".set noreorder\n\t"
        "lqc2 $vf4, 0x0(%1)\n\t"
        "mfc1 $8, %2\n\t"
        "qmtc2 $8, $vf5\n\t"
        "vmulx.xyzw $vf6, $vf4, $vf5x\n\t"
        "sqc2 $vf6, 0x0(%0)\n\t"
        ".set reorder"
        : : "r"(&out), "r"(&v), "f"(f) : "$8", "memory");
#endif
}

// out += v * f
static inline void AddScaledVector(VIVect4 &out, const VIVect4 &v, float f)
{
#ifdef FAYDARK_PC
    for (int i = 0; i < 4; i++)
        out[i] += v[i] * f;
#else
    asm volatile(
        ".set noreorder\n\t"
        "lqc2 $vf3, 0x0(%0)\n\t"
        "lqc2 $vf4, 0x0(%1)\n\t"
        "mfc1 $8, %2\n\t"
        "qmtc2 $8, $vf5\n\t"
        "vmulx.xyzw $vf6, $vf4, $vf5x\n\t"
        "vadd.xyzw $vf3, $vf3, $vf6\n\t"
        "sqc2 $vf3, 0x0(%0)\n\t"
        ".set reorder"
        : : "r"(&out), "r"(&v), "f"(f) : "$8", "memory");
#endif
}

#ifdef FAYDARK_PC
// out = v * m (a row vector): what the VU0 blocks of vimatrix44_vu0.cpp and sceVu0ApplyMatrix do
static inline void TransformVector(VIVect4 &out, const VIMatrix44 &m, const VIVect4 &v)
{
    float r[4];
    for (int j = 0; j < 4; j++)
        r[j] = m.row[0][j] * v.x + m.row[1][j] * v.y + m.row[2][j] * v.z + m.row[3][j] * v.w;
    for (int j = 0; j < 4; j++)
        out[j] = r[j];
}
#endif

#endif
