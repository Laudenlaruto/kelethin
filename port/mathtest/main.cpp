// The engine's math on this machine against the retail game: the same random input goes through our C++ and, in the interpreter of port/ee, through the
// game's own instructions; then every number either of them wrote is compared.
//   mathtest <retail elf> [rounds] [ps2 [cut]]     ps2: round like the PS2's FPU (towards zero, no denormals)
//                                                 cut: divisions of the reference too, as this machine then does
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <new>
#include <type_traits>
#include <vector>
#include <string>
#include <sstream>
#include <algorithm>
#include "../ee/ee.h"
#define VIVECT3D_OPERATORS
#define VIVECT4_PROJECT
#include "vimath.h"
#include "decl.inc"

struct Args { void *p[8]; float f[8]; double d[8]; int i[8]; unsigned char out[128]; };
struct Call { const char *name; uint32_t at; const char *kinds; int dtor; int ret; void (*run)(Args &); };
// what a call returns: 0 nothing, 1 int, 2 float, 3 double, else the size of a class
template <class T> constexpr int kind() { if constexpr (std::is_void_v<T>) return 0; else if constexpr (std::is_same_v<T, int>) return 1; else if constexpr (std::is_same_v<T, float>) return 2; else if constexpr (std::is_same_v<T, double>) return 3; else return sizeof(T); }
template <class F> void keep(Args &a, F f) { if constexpr (std::is_void_v<decltype(f())>) f(); else { auto v = f(); memcpy(a.out, &v, sizeof v); } }
#define KIND(e) kind<decltype([](Args &a) { return e; }(*(Args *)0))>()
#define KEEP(e) keep(a, [&] { return e; })
static const Call calls[] = {
#include "calls.inc"
};

static uint64_t seed = 88172645463325252ull;
static double rnd() { seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17; return (seed >> 11) / 9007199254740992.0; }
static double rnd(double a, double b) { return a + (b - a) * rnd(); }

template <class T> static void quat(T *q, int off = 0) { double l = 0, v[4]; for (int i = 0; i < 4; i++) { v[i] = rnd(-1, 1); l += v[i] * v[i]; } for (int i = 0; i < 4; i++) q[off + i] = (T)(v[i] / sqrt(l)); }
template <class T> static void matrix4(T *m, bool free)
{
    if (free) return;               // as filled
    double q[4]; quat(q); double x = q[0], y = q[1], z = q[2], w = q[3], s = rnd(0.25, 3);
    double r[9] = { 1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w), 2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w), 2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y) };
    for (int i = 0; i < 3; i++) { for (int j = 0; j < 3; j++) m[4 * i + j] = (T)(r[3 * i + j] * s); m[4 * i + 3] = 0; m[12 + i] = (T)rnd(-50, 50); }
    m[15] = 1;
}

const int SIZE = 512;
static bool isd(const std::string &k) { return k == "double" || k == "double*" || (k.size() > 3 && k.compare(0, 2, "VI") == 0 && k.back() == 'D'); }
static void fill(const std::string &k, unsigned char *b)
{
    bool nice = rnd() < 0.7;
    if (isd(k)) {
        double *v = (double *)b; for (int i = 0; i < SIZE / 8; i++) v[i] = rnd(-4, 4);
        if (k == "VIMatrix44D") matrix4(v, !nice);
        if (k == "VIQuatD" && nice) quat(v);
        return;
    }
    float *v = (float *)b; for (int i = 0; i < SIZE / 4; i++) v[i] = (float)rnd(-4, 4);
    if (k == "VIMatrix44") matrix4(v, !nice);
    if (k == "VIQuat" && nice) quat(v);
    if (k == "VIBBox") for (int i = 0; i < 3; i++) if (v[i] > v[i + 3]) std::swap(v[i], v[i + 3]);
    if (k == "VISphere") v[3] = fabsf(v[3]);
}

int main(int n, char **v)
{
    EE ee(v[1]);
    int rounds = n > 2 ? atoi(v[2]) : 1000;
    bool ps2 = n > 3;
    EE::cutDivision = n > 4;
    printf("%d functions, %d rounds each, this machine rounds %s\n", (int)(sizeof calls / sizeof *calls), rounds, ps2 ? "like the PS2" : "to nearest");
    long numbers = 0, same = 0, bad = 0, results = 0, resdiff = 0; int perfect = 0, broken = 0, close = 0;
    struct Line { double worst; std::string text; }; std::vector<Line> lines;
    for (const Call &c : calls) {
        std::vector<std::string> kinds; { std::stringstream s(c.kinds); std::string k; while (s >> k) kinds.push_back(k); }
        long fn = 0, fs = 0, fr = 0; double worst = 0; bool failed = false;
        for (int round = 0; round < rounds && !failed; round++) {
            Args a; memset(&a, 0, sizeof a);
            alignas(16) unsigned char buf[8][SIZE], was[8][SIZE];
            const uint32_t base = 0x1C00000; const bool cls = c.ret > 3;
            uint64_t ints[8]; float fl[8]; int ni = 0, nf = 0, np = 0, nd = 0, nn = 0; double top = 1;
            if (cls) { memset(&ee.at<char>(base + 8 * SIZE), 0, 128); ints[ni++] = base + 8 * SIZE; }
            bool three = strstr(c.name, "VIMatrix33::") != 0, points = strstr(c.name, "Init(") != 0, slerp = strstr(c.name, "Slerp") != 0;
            for (const std::string &k : kinds) {
                if (k == "float") { float x = (float)(slerp ? rnd() : rnd(-6.3, 6.3)); a.f[nf] = x; fl[nf++] = x; }
                else if (k == "double") { double x = slerp ? rnd() : rnd(-6.3, 6.3); a.d[nd++] = x; memcpy(&ints[ni++], &x, 8); }
                else if (k == "int") { int x = points ? 1 + (int)rnd(0, 8) : (int)rnd(0, three ? 3 : 4); a.i[nn++] = x; ints[ni++] = (uint64_t)(int64_t)x; }
                else { fill(k, buf[np]); memcpy(&ee.at<char>(base + np * SIZE), buf[np], SIZE); memcpy(was[np], buf[np], SIZE); a.p[np] = buf[np]; ints[ni++] = base + np * SIZE; np++; }
            }
            if (c.dtor) ints[ni++] = 2;         // destroy, do not free
            ee.call(c.at, ints, ni, fl, nf);
            if (ee.error) { failed = true; break; }
            uint64_t m0; asm volatile("mrs %0, fpcr" : "=r"(m0));
            if (ps2) asm volatile("msr fpcr, %0\n\tisb" : : "r"(m0 | 1ull << 24 | 3ull << 22));
            c.run(a);
            asm volatile("msr fpcr, %0\n\tisb" : : "r"(m0));
            auto numbersOf = [&](const void *ours, const void *theirs, const void *before, int size, bool d) {
                int step = d ? 8 : 4;
                auto at = [&](const void *p, int o) { double x; float y; if (d) { memcpy(&x, (char *)p + o, 8); return x; } memcpy(&y, (char *)p + o, 4); return (double)y; };
                double big = top; for (int o = 0; o < size; o += step) { double x = fabs(at(theirs, o)); if (x < 1e30) big = std::max(big, x); }
                for (int o = 0; o < size; o += step) {
                    if (before && !memcmp((char *)ours + o, (char *)before + o, step) && !memcmp((char *)theirs + o, (char *)before + o, step)) continue;   // input
                    fn++;
                    if (!memcmp((char *)ours + o, (char *)theirs + o, step)) { fs++; continue; }
                    double x = at(ours, o), y = at(theirs, o);
                    if (x == y) { fs++; continue; }     // 0 and -0
                    double e = fabs(x - y) / big; if (!(e < 1e30)) e = 1e30;
                    worst = std::max(worst, d ? e * 1e9 : e);           // doubles are held to a billion times more
                }
            };
            for (int i = 0, k = 0; k < (int)kinds.size(); k++) {
                if (kinds[k] == "float" || kinds[k] == "double" || kinds[k] == "int") continue;
                numbersOf(buf[i], &ee.at<char>(base + i * SIZE), was[i], SIZE, isd(kinds[k])); i++;
            }
            if (c.ret == 1) { results++; if (*(int *)a.out != (int)ee.r[2].lo) fr++; }
            else if (c.ret == 2) numbersOf(a.out, &ee.f[0], 0, 4, false);
            else if (c.ret == 3) numbersOf(a.out, &ee.r[2].lo, 0, 8, true);
            else if (cls) numbersOf(a.out, &ee.at<char>(base + 8 * SIZE), 0, c.ret, isd(kinds[0]));
        }
        char t[300];
        snprintf(t, sizeof t, "  %-62.62s %s worst %.1e%s", c.name, failed ? "FAILED" : fs == fn && !fr ? "identical" : "close    ", worst, fr ? (" yes/no answers that differ: " + std::to_string(fr) + " of " + std::to_string(rounds)).c_str() : "");
        lines.push_back({ failed ? 1e40 : worst + fr, t });
        numbers += fn; same += fs; resdiff += fr;
        if (failed) broken++; else if (fs == fn && !fr) perfect++; else if (worst < 1e-5 && fr * 1000 <= rounds) close++; else bad++;
    }
    std::sort(lines.begin(), lines.end(), [](const Line &a, const Line &b) { return a.worst > b.worst; });
    printf("identical in every number: %d   within rounding: %d   to look at: %ld   not run: %d\n", perfect, close, bad, broken);
    printf("numbers compared: %ld, identical %.3f %%; yes/no answers: %ld, different %ld\n", numbers, 100.0 * same / numbers, results, resdiff);
    for (size_t i = 0; i < lines.size() && i < 32; i++) puts(lines[i].text.c_str());
}
