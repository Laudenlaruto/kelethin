// The vector operations that programs.cpp is written with: ARM's own on ARM, the same ones made of SSE2 on x86-64 (every such processor has it, so no flags are needed). Bit for bit the same
// results with the settings of Numbers, also where the two machines differ by themselves: what is not a number, the zeros' signs, denormals, and integers that are too large.
// port/render/test/neon.cpp compares every one of them. Only what programs.cpp needs is here.
#pragma once
#include <cstdint>
#include <cstring>

#if defined(__aarch64__)
#include <arm_neon.h>

#define APART
namespace render {
// The VU cuts every result off and has no denormals; only division and square root round to the nearest number.
struct Numbers {
    uint64_t before;
    Numbers()
    {
        __asm__ volatile("mrs %0, fpcr" : "=r"(before));
        __asm__ volatile("msr fpcr, %0" : : "r"(before | 3ull << 22 | 1ull << 24));
    }
    ~Numbers() { __asm__ volatile("msr fpcr, %0" : : "r"(before)); }
};
inline float add(float a, float b) { return a + b; }
inline float times(float a, float b) { return a * b; }
}  // namespace render

#elif defined(__x86_64__)
#include <emmintrin.h>

#define APART __attribute__((noinline))         // so that no calculation is moved in front of the new settings or behind the old ones
typedef __m128 float32x4_t, float32x2_t;        // of two only the lower half counts
typedef int32_t int32x4_t __attribute__((vector_size(16)));
typedef uint32_t uint32x4_t __attribute__((vector_size(16)));

namespace render {
struct Numbers {
    unsigned before = _mm_getcsr();
    Numbers() { _mm_setcsr(before | 3u << 13 | 1u << 15 | 1u << 6); }           // cut off; no denormals as results, none as operands
    ~Numbers() { _mm_setcsr(before); }
};

// What ARM answers when the result is not a number: the operand that is none, a signalling one before a quiet one, the first before the second (as they
// stand in the code; on ARM the compiler may change their order); without one the positive pattern
inline uint32_t noNumber(uint32_t a, uint32_t b)
{
    const bool na = a << 1 > 0xFF000000, nb = b << 1 > 0xFF000000;
    const uint32_t quiet = 0x00400000;
    if (na && !(a & quiet)) return a | quiet;
    if (nb && !(b & quiet)) return b | quiet;
    return na ? a : nb ? b : 0x7FC00000;
}
__attribute__((noinline, cold)) inline __m128 repair(__m128 r, __m128 a, __m128 b, int lanes)
{
    uint32_t x[4], y[4], z[4];
    memcpy(x, &a, 16), memcpy(y, &b, 16), memcpy(z, &r, 16);
    for (int i = 0; i < 4; i++)
        if (lanes >> i & 1)
            z[i] = noNumber(x[i], y[i]);
    memcpy(&r, z, 16);
    return r;
}
inline __m128 checked(__m128 r, __m128 a, __m128 b)
{
    const int lanes = _mm_movemask_ps(_mm_cmpunord_ps(r, r));
    return __builtin_expect(lanes, 0) ? repair(r, a, b, lanes) : r;
}
inline float checked(float r, float a, float b)
{
    if (__builtin_expect(r == r, 1)) return r;
    uint32_t x, y;
    memcpy(&x, &a, 4), memcpy(&y, &b, 4);
    x = noNumber(x, y);
    memcpy(&r, &x, 4);
    return r;
}
inline __m128 signs() { return _mm_castsi128_ps(_mm_set1_epi32(INT32_MIN)); }
// The larger or smaller ones, but for the lanes with no number: a denormal as the zero of its sign
inline __m128 chosen(__m128 r, __m128 a, __m128 b)
{
    r = _mm_and_ps(r, _mm_or_ps(_mm_cmpneq_ps(r, _mm_setzero_ps()), signs()));
    const int lanes = _mm_movemask_ps(_mm_cmpunord_ps(a, b));
    return __builtin_expect(lanes, 0) ? repair(r, a, b, lanes) : r;
}
inline float add(float a, float b) { return checked(a + b, a, b); }
inline float times(float a, float b) { return checked(a * b, a, b); }
}  // namespace render

// ---- to and from memory, and from lane to lane: the bits as they are
inline float32x4_t vld1q_f32(const float *p) { return _mm_loadu_ps(p); }
inline int32x4_t vld1q_s32(const int32_t *p) { return (int32x4_t)_mm_loadu_si128((const __m128i *)p); }
inline void vst1q_f32(float *p, float32x4_t v) { _mm_storeu_ps(p, v); }
inline void vst1_f32(float *p, float32x2_t v) { _mm_storel_pi((__m64 *)p, v); }
inline float32x2_t vget_low_f32(float32x4_t v) { return v; }
inline float32x4_t vdupq_n_f32(float n) { return _mm_set1_ps(n); }
inline float vgetq_lane_f32(float32x4_t v, int i) { return v[i]; }
inline int32_t vgetq_lane_s32(int32x4_t v, int i) { return v[i]; }
inline uint32_t vgetq_lane_u32(uint32x4_t v, int i) { return v[i]; }
inline float32x4_t vsetq_lane_f32(float n, float32x4_t v, int i) { v[i] = n; return v; }
inline int32x4_t vsetq_lane_s32(int32_t n, int32x4_t v, int i) { v[i] = n; return v; }
inline float32x4_t vreinterpretq_f32_s32(int32x4_t v) { return (float32x4_t)v; }
inline int32x4_t vreinterpretq_s32_f32(float32x4_t v) { return (int32x4_t)v; }
inline uint32x4_t vreinterpretq_u32_f32(float32x4_t v) { return (uint32x4_t)v; }
#define vdupq_laneq_f32(v, i) _mm_shuffle_ps(v, v, (i) * 0x55)
#define vextq_f32(a, b, i) _mm_castsi128_ps(_mm_or_si128(_mm_srli_si128(_mm_castps_si128(a), (i) * 4), _mm_slli_si128(_mm_castps_si128(b), 16 - (i) * 4)))
#define vshrq_n_u32(v, n) ((uint32x4_t)_mm_srli_epi32((__m128i)(v), n))

// ---- calculations
inline float32x4_t vaddq_f32(float32x4_t a, float32x4_t b) { return render::checked(_mm_add_ps(a, b), a, b); }
inline float32x4_t vsubq_f32(float32x4_t a, float32x4_t b) { return render::checked(_mm_sub_ps(a, b), a, b); }
inline float32x4_t vmulq_f32(float32x4_t a, float32x4_t b) { return render::checked(_mm_mul_ps(a, b), a, b); }
inline float32x4_t vmulq_n_f32(float32x4_t a, float b) { return vmulq_f32(a, _mm_set1_ps(b)); }
#define vmulq_laneq_f32(a, b, i) vmulq_f32(a, vdupq_laneq_f32(b, i))
inline float32x4_t vnegq_f32(float32x4_t v) { return _mm_xor_ps(v, render::signs()); }
inline float32x4_t vabsq_f32(float32x4_t v) { return _mm_andnot_ps(render::signs(), v); }
// Of two zeros SSE gives the second, so both ways round: the signs that they share, or that one of them has
inline float32x4_t vmaxq_f32(float32x4_t a, float32x4_t b) { return render::chosen(_mm_and_ps(_mm_max_ps(a, b), _mm_max_ps(b, a)), a, b); }
inline float32x4_t vminq_f32(float32x4_t a, float32x4_t b) { return render::chosen(_mm_or_ps(_mm_min_ps(a, b), _mm_min_ps(b, a)), a, b); }
inline float vmaxvq_f32(float32x4_t v)
{
    const __m128 m = vmaxq_f32(_mm_shuffle_ps(v, v, 0x88), _mm_shuffle_ps(v, v, 0xDD));         // the larger one of lanes 0 and 1, and that of 2 and 3
    return vgetq_lane_f32(vmaxq_f32(m, _mm_shuffle_ps(m, m, 0x55)), 0);
}
inline uint32x4_t vcgtq_f32(float32x4_t a, float32x4_t b) { return (uint32x4_t)_mm_cmpgt_ps(a, b); }
inline uint32x4_t vcltq_f32(float32x4_t a, float32x4_t b) { return (uint32x4_t)_mm_cmplt_ps(a, b); }
inline float32x4_t vcvtq_f32_s32(int32x4_t v) { return _mm_cvtepi32_ps((__m128i)v); }
// SSE answers 0x80000000 to everything that does not fit: right for what is too small; too large becomes 0x7FFFFFFF, and no number becomes 0
inline int32x4_t vcvtq_s32_f32(float32x4_t v)
{
    const __m128i r = _mm_xor_si128(_mm_cvttps_epi32(v), _mm_castps_si128(_mm_cmpge_ps(v, _mm_set1_ps(0x1p31f))));
    return (int32x4_t)_mm_and_si128(r, _mm_castps_si128(_mm_cmpord_ps(v, v)));
}
inline int32x4_t vcvtq_n_s32_f32(float32x4_t v, int bits) { return vcvtq_s32_f32(_mm_mul_ps(v, _mm_set1_ps(float(1ull << bits)))); }        // in 1/2^bits, 1 to 32

#else
#error "programs.cpp needs an ARM or x86 processor with 64 bits"
#endif
