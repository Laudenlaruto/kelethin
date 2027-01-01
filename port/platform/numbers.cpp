// Division of single precision: the one calculation (with the square root, ps2_sqrtf) that the PS2's processor rounds to nearest, as PCSX2 has it, while everything else is
// cut off. cc.py puts these calls into the game's code.
#include <cstdint>

#if defined(__aarch64__)
// Single precision knows no numbers near zero, and what is too large (a division by zero, too) becomes the largest number.
extern "C" float ps2_fdiv(float a, float b)
{
    uint64_t before;
    float r;
    __asm__ volatile("mrs %0, fpcr" : "=r"(before));
    if (!(before >> 22 & 3))
        return a / b;                           // nobody asked for the PS2's numbers
    __asm__ volatile("msr fpcr, %0" : : "r"((before & ~(3ull << 22)) | 1ull << 24));
    __asm__ volatile("fdiv %s0, %s1, %s2" : "=w"(r) : "w"(a), "w"(b));
    __asm__ volatile("msr fpcr, %0" : : "r"(before));
    uint32_t bits, x, y;
    __builtin_memcpy(&bits, &r, 4);
    if ((bits & 0x7F800000) == 0x7F800000) {
        __builtin_memcpy(&x, &a, 4);
        __builtin_memcpy(&y, &b, 4);
        bits = ((x ^ y) & 0x80000000) | 0x7F7FFFFF;
        __builtin_memcpy(&r, &bits, 4);
    }
    return r;
}

// The square root is rounded to nearest, too, and of a number below zero it is that of the number without its sign.
extern "C" float ps2_sqrtf(float x)
{
    uint64_t before;
    __asm__ volatile("mrs %0, fpcr" : "=r"(before));
    if (!(before >> 22 & 3))
        return __builtin_sqrtf(x);
    __asm__ volatile("msr fpcr, %0" : : "r"((before & ~(3ull << 22)) | 1ull << 24));
    __asm__ volatile("fabs %s0, %s0\n\tfsqrt %s0, %s0" : "+w"(x));
    __asm__ volatile("msr fpcr, %0" : : "r"(before));
    return x;
}
#elif defined(__x86_64__)
// The same results with SSE, to the last bit: what the Mac has is what the port was compared with the PS2 on.
static inline uint32_t bitsOf(float x)
{
    uint32_t n;
    __builtin_memcpy(&n, &x, 4);
    return n;
}

static inline float ofBits(uint32_t n)
{
    float x;
    __builtin_memcpy(&x, &n, 4);
    return x;
}

static inline bool notANumber(uint32_t n) { return (n & 0x7FFFFFFF) > 0x7F800000; }

// Which of two that are no numbers a calculation hands on, and the sign of a new one, is not the same on both processors.
static inline float noNumber(uint32_t x, uint32_t y)
{
    const uint32_t quiet = 0x400000;
    if (notANumber(x) && !(x & quiet)) return ofBits(x | quiet);
    if (notANumber(y) && !(y & quiet)) return ofBits(y | quiet);
    return ofBits(notANumber(x) ? x : notANumber(y) ? y : 0x7FC00000);
}

extern "C" float ps2_fdiv(float a, float b)
{
    uint32_t before, now;
    float r = a;
    __asm__ volatile("stmxcsr %0" : "=m"(before));
    if (!(before & 0x6000)) {                   // nobody asked for the PS2's numbers
        __asm__ volatile("divss %1, %0" : "+x"(r) : "x"(b));
        return notANumber(bitsOf(r)) ? noNumber(bitsOf(a), bitsOf(b)) : r;
    }
    now = (before & ~0x6000u) | 0x8040;         // to nearest; nothing near zero comes out (8000) or goes in (40)
    __asm__ volatile("ldmxcsr %2\n\tdivss %1, %0\n\tldmxcsr %3" : "+x"(r) : "x"(b), "m"(now), "m"(before));
    if ((bitsOf(r) & 0x7F800000) == 0x7F800000)
        r = ofBits(((bitsOf(a) ^ bitsOf(b)) & 0x80000000) | 0x7F7FFFFF);
    return r;
}

extern "C" float ps2_sqrtf(float x)
{
    uint32_t before, now;
    __asm__ volatile("stmxcsr %0" : "=m"(before));
    if (!(before & 0x6000)) {
        float r;
        __asm__ volatile("sqrtss %1, %0" : "=x"(r) : "x"(x));
        return notANumber(bitsOf(r)) ? noNumber(bitsOf(x), 0) : r;
    }
    x = ofBits(bitsOf(x) & 0x7FFFFFFF);
    now = (before & ~0x6000u) | 0x8040;
    __asm__ volatile("ldmxcsr %1\n\tsqrtss %0, %0\n\tldmxcsr %2" : "+x"(x) : "m"(now), "m"(before));
    return x;
}

// Double precision is divided as everything else is calculated; only the sign of 0.0 / 0.0 is the other one here.
extern "C" double ps2_ddiv(double a, double b)
{
    double r = a;
    __asm__ volatile("divsd %1, %0" : "+x"(r) : "x"(b));
    if (__builtin_expect(r != r, 0) && a == a && b == b) {
        const uint64_t none = 0x7FF8000000000000;
        __builtin_memcpy(&r, &none, 8);
    }
    return r;
}
#else
#error "numbers.cpp: this processor's way of rounding is not written yet"
#endif
