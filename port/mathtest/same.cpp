// The same random numbers through the same functions on two machines: prints one line for every function, and the lines must be the same (same.py builds and compares).
//   same [rounds]                  each line: what went in, all results, all results with one sign for "no number" and 0 for what is
//                                  too near to zero to count, how many were none
//   same [rounds] NAME             every result of one function
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

#include "port/mathtest/same.h"
#include "port/platform/platform.h"
#define VIVECT3D_OPERATORS
#define VIVECT4_PROJECT
#include "src/engine/vimath.h"
#if __has_include("decl.inc")
#include "decl.inc"
#endif

extern "C" float ps2_fdiv(float, float);
extern "C" float ps2_sqrtf(float);

// ---- the engine's mathematics, by the list that mathtest has

struct Args { void *p[8]; float f[8]; double d[8]; int i[8]; unsigned char out[128]; };
struct Call { const char *name; uint32_t at; const char *kinds; int dtor; int ret; void (*run)(Args &); };
template <class T> constexpr int kind() { if constexpr (std::is_void_v<T>) return 0; else if constexpr (std::is_same_v<T, int>) return 1; else if constexpr (std::is_same_v<T, double>) return 3; else return sizeof(T); }
template <class F> void keep(Args &a, F f) { if constexpr (std::is_void_v<decltype(f())>) f(); else { auto v = f(); memcpy(a.out, &v, sizeof v); } }
#define KIND(e) kind<decltype([](Args &a) { return e; }(*(Args *)0))>()
#define KEEP(e) keep(a, [&] { return e; })
static const Call calls[] = {
#if __has_include("calls.inc")
#include "calls.inc"
#endif
    {nullptr, 0, "", 0, 0, nullptr}};

// ---- random numbers, made of whole ones only

static uint64_t seed;
static uint64_t bits()
{
    seed += 0x9E3779B97F4A7C15ull;
    uint64_t z = seed;
    z = (z ^ z >> 30) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ z >> 27) * 0x94D049BB133111EBull;
    return z ^ z >> 31;
}
static float single(uint32_t n) { float x; memcpy(&x, &n, 4); return x; }
static double twice(uint64_t n) { double x; memcpy(&x, &n, 8); return x; }

static float anyNumber(Wild wild)
{
    static const uint32_t odd[] = {0, 0x3F800000, 0x7F800000, 0x7FC00000, 0x7F800001, 0x7FFFFFFF, 0x00000001, 0x007FFFFF, 0x00800000, 0x00800001, 0x7F7FFFFF, 0x4F000000, 0x4EFFFFFF, 0x4F800000, 0x4F7FFFFF,
                                   0x5F000000, 0x5F800000, 0x5EFFFFFF, 0x47000000, 0x47800000, 0x43000000, 0x43800000, 0x3F000000, 0x3FFFFFFF, 0x3F7FFFFF, 0x40490FDB, 0x3FC90FDB, 0x7FA12345, 0x7FD54321};
    const uint64_t n = bits();
    const uint32_t sign = n >> 63 << 31, low = uint32_t(n) & 0x7FFFFF;
    const int way = n >> 32 & 15;
    if (wild >= FINITE && way < 4) return single(odd[(n >> 40) % (sizeof odd / sizeof *odd)] | sign);
    if (wild >= FINITE && way < 8) return single(uint32_t(n));
    if (wild != TAME && way < 12) return single(sign | uint32_t(1 + (n >> 40) % 254) << 23 | low);
    return single(sign | uint32_t(122 + (n >> 40) % 8) << 23 | low);              // 1/32 to 8
}
static double anyNumber2(Wild wild)
{
    static const uint64_t odd[] = {0, 0x3FF0000000000000, 0x7FF0000000000000, 0x7FF8000000000000, 0x7FF0000000000001, 1, 0x000FFFFFFFFFFFFF, 0x0010000000000000, 0x7FEFFFFFFFFFFFFF, 0x41E0000000000000,
                                   0x41DFFFFFFFC00000, 0x41F0000000000000, 0x43E0000000000000, 0x43F0000000000000, 0x3FE0000000000000, 0x3FEFFFFFFFFFFFFF, 0x3FF921FB54442D18, 0x47EFFFFFE0000000,
                                   0x47EFFFFFF0000000, 0x3810000000000000, 0x380FFFFFFFFFFFFF, 0x36A0000000000000, 0x7FF8000012345678, 0x7FF4000012345678};
    const uint64_t n = bits(), m = bits(), sign = n >> 63 << 63, low = m & 0xFFFFFFFFFFFFF;
    const int way = n >> 32 & 15;
    if (wild >= FINITE && way < 4) return twice(odd[(n >> 40) % (sizeof odd / sizeof *odd)] | sign);
    if (wild >= FINITE && way < 6) return twice(m);
    if (wild != TAME && way < 10) return twice(sign | uint64_t(1023 - 130 + (n >> 40) % 260) << 52 | low);
    if (way == 10) return anyNumber(wild);
    return twice(sign | uint64_t(1018 + (n >> 40) % 8) << 52 | low);
}
static float number(Wild wild)
{
    float x = anyNumber(wild);
    while (wild == FINITE && std::isnan(x - x)) x = anyNumber(wild);
    return x;
}
static double number2(Wild wild)
{
    double x = anyNumber2(wild);
    while (wild == FINITE && std::isnan(x - x)) x = anyNumber2(wild);
    return x;
}
static long whole()
{
    static const long odd[] = {0, 1, -1, 2, 31, 32, 33, 63, 64, 65, INT32_MIN, INT32_MAX, INT64_MIN, INT64_MAX, -32768, 32767, 65536, -128, 127, 255, 256};
    const uint64_t n = bits();
    return (n & 3) == 0 ? odd[(n >> 8) % (sizeof odd / sizeof *odd)] : (n & 3) == 1 ? long(n >> 8 & 0xFF) - 128 : (n & 3) == 2 ? long(int32_t(n >> 16)) : long(bits());
}

// ---- what comes out

struct Sum {
    uint64_t exact = 1469598103934665603ull, plain = exact;
    long none = 0;
    static void add(uint64_t &to, uint64_t v) { to = (to ^ v) * 1099511628211ull; to ^= to >> 29; }
    void value(uint64_t v) { add(exact, v), add(plain, v); }
    void value(float x) { uint32_t n; memcpy(&n, &x, 4); bool no = (n & 0x7FFFFFFF) > 0x7F800000; none += no; add(exact, n), add(plain, no ? 0x7FC00000 : n & 0x7F800000 ? n : n & 0x80000000); }
    void value(double x) { uint64_t n; memcpy(&n, &x, 8); bool no = (n << 1) > 0xFFE0000000000000ull; none += no; add(exact, n), add(plain, no ? 0x7FF8000000000000ull : n & 0x7FF0000000000000ull ? n : n & 1ull << 63); }
};
static const char *only;
static long rounds;
static void line(const char *name, const char *mode, const Sum &in, const Sum &out)
{
    if (!only) printf("%-70.70s %-9s in %016llx out %016llx %016llx none %ld\n", name, mode, (unsigned long long)in.exact, (unsigned long long)out.exact, (unsigned long long)out.plain, out.none);
}
static uint32_t show(float x) { uint32_t n; memcpy(&n, &x, 4); return n; }
static unsigned long long show(double x) { unsigned long long n; memcpy(&n, &x, 8); return n; }

static const char *const MODES[] = {"tame", "wide", "finite", "any"};

static void direct(bool ps2)
{
    // pairs near every border: mantissas that lie close together, results just above and below the smallest and the largest number
    Sum in, quotients, roots, last;
    seed = 1;
    const char *mode = ps2 ? "ps2" : "machine's";
    for (long k = 0; k < rounds * 1000; k++) {
        float a = number(ANY), b = number(ANY);
        const uint64_t n = bits();
        if ((k & 3) == 1) {                                                 // a / b next to the smallest or the largest number
            uint32_t m = uint32_t(n) & 0x7FFFFF, e = 1 + (n >> 24) % 120, to = n >> 40 & 1 ? 1 + (n >> 41) % 3 : 252 + (n >> 41) % 4;
            b = single((e + 5) << 23 | m);
            int top = int(e) + 5 + int(to) - 127;
            if (top < 1) b = single((e + 127) << 23 | m), top = int(e + 127) + int(to) - 127;
            if (top > 254) top = 254;
            a = single(uint32_t(n >> 50 & 1) << 31 | uint32_t(top) << 23 | ((m + int(n >> 52 & 7) - 4) & 0x7FFFFF));
        } else if ((k & 3) == 2)
            b = single((show(b) & 0xFF800000) | ((show(a) + (n & 15) - 8) & 0x7FFFFF));
        in.value(uint64_t(show(a)) << 32 | show(b));
        float q, r;
        if (ps2) {
            PS2Numbers on;
            q = ps2_fdiv(a, b), r = ps2_sqrtf(a);
        } else
            q = ps2_fdiv(a, b), r = ps2_sqrtf(a);
        quotients.value(q), roots.value(r);
        if (only && !strcmp(only, "ps2_fdiv")) printf("%s %08x / %08x = %08x\n", mode, show(a), show(b), show(q));
        if (only && !strcmp(only, "ps2_sqrtf")) printf("%s root of %08x = %08x\n", mode, show(a), show(r));
    }
    line("ps2_fdiv", mode, in, quotients);
    line("ps2_sqrtf", mode, in, roots);
}

int main(int n, char **v)
{
    rounds = n > 1 ? atol(v[1]) : 1000;
    only = n > 2 ? v[2] : nullptr;
    setvbuf(stdout, nullptr, _IOLBF, 1 << 16);
    direct(true), direct(false);
    for (Test *t = gameTests; t->name; t++) {
        if (only && strcmp(only, t->name)) continue;
        for (int w = TAME; w <= t->most; w++) {
            Sum inSum, outSum;
            seed = 1000 + w;
            for (long k = 0; k < rounds; k++) {
                In in;
                Out out;
                memset(&out, 0, sizeof out);
                for (float &x : in.f) x = number(Wild(w)), inSum.value(uint64_t(show(x)));
                for (double &x : in.d) x = number2(Wild(w)), inSum.value(uint64_t(show(x)));
                for (int &x : in.i) x = int(whole()), inSum.value(uint64_t(x));
                for (long &x : in.l) x = whole(), inSum.value(uint64_t(x));
                {
                    PS2Numbers on;
                    t->run(in, out);
                }
                for (float x : out.f) outSum.value(x);
                for (double x : out.d) outSum.value(x);
                for (long x : out.i) outSum.value(uint64_t(x));
                if (only) {
                    for (int i = 0; i < 80; i++) if (show(out.f[i])) printf("%s %ld f[%d] = %08x\n", MODES[w], k, i, show(out.f[i]));
                    for (int i = 0; i < 16; i++) if (show(out.d[i])) printf("%s %ld d[%d] = %016llx\n", MODES[w], k, i, show(out.d[i]));
                    for (int i = 0; i < 64; i++) if (out.i[i]) printf("%s %ld i[%d] = %lx\n", MODES[w], k, i, out.i[i]);
                }
            }
            line(t->name, MODES[w], inSum, outSum);
        }
    }
    for (const Call *c = calls; c->name; c++) {
        if (only && strcmp(only, c->name)) continue;
        std::vector<std::string> kinds;
        { std::stringstream s(c->kinds); std::string k; while (s >> k) kinds.push_back(k); }
        for (int w = TAME; w <= ANY; w++) {
            Sum inSum, outSum;
            seed = 5000 + w;
            for (long k = 0; k < rounds; k++) {
                const int SIZE = 512;
                alignas(16) unsigned char buffer[8][SIZE];
                bool twos[8] = {};
                Args a;
                memset((void *)&a, 0, sizeof a);
                int nf = 0, nd = 0, ni = 0, np = 0;
                for (const std::string &k2 : kinds) {
                    if (k2 == "float") a.f[nf++] = number(Wild(w));
                    else if (k2 == "double") a.d[nd++] = number2(Wild(w));
                    else if (k2 == "int") a.i[ni++] = strstr(c->name, "Init(") ? 1 + bits() % 8 : bits() % 3;
                    else {
                        twos[np] = k2 == "double*" || (k2.size() > 3 && k2.compare(0, 2, "VI") == 0 && k2.back() == 'D');
                        for (int i = 0; i < SIZE / 8; i++) {
                            double d = number2(Wild(w));
                            float f[2] = {number(Wild(w)), number(Wild(w))};
                            memcpy(buffer[np] + 8 * i, twos[np] ? (void *)&d : (void *)f, 8);
                        }
                        for (int i = 0; i < SIZE / 8; i++) { uint64_t x; memcpy(&x, buffer[np] + 8 * i, 8); inSum.value(x); }
                        a.p[np] = buffer[np];
                        np++;
                    }
                }
                {
                    PS2Numbers on;
                    c->run(a);
                }
                auto numbers = [&](const unsigned char *at, int size, bool two, const char *what) {
                    for (int i = 0; i + (two ? 8 : 4) <= size; i += two ? 8 : 4) {
                        float f;
                        double d;
                        if (two) memcpy(&d, at + i, 8), outSum.value(d);
                        else memcpy(&f, at + i, 4), outSum.value(f);
                        if (only && (two ? show(d) != 0 : show(f) != 0)) printf("%s %ld %s+%d = %llx\n", MODES[w], k, what, i, two ? show(d) : (unsigned long long)show(f));
                    }
                };
                for (int i = 0; i < np; i++) numbers(buffer[i], SIZE, twos[i], "memory");
                numbers(a.out, c->ret == 1 ? 4 : c->ret == 3 ? 8 : c->ret, c->ret == 3 || (c->ret > 4 && np && twos[0]), "result");
            }
            line(c->name, MODES[w], inSum, outSum);
        }
    }
}
