// Every operation of neon.h with special and random bit patterns: what ARM answers is right, and its sums are written down here, so that another machine can be compared.
//   clang++ -std=c++20 -O2 -Wall -fwrapv -I. port/render/test/neon.cpp -o build/port/test_neon && build/port/test_neon
// With the name of an operation it prints every result of the special numbers: for finding the place where two machines differ.
#include "port/render/neon.h"
#include <cstdio>
#include <vector>

typedef uint32_t U;
struct Q { U w[4]; };
static float32x4_t f(const Q &q) { float v[4]; memcpy(v, &q, 16); return vld1q_f32(v); }
static int32x4_t s(const Q &q) { int32_t v[4]; memcpy(v, &q, 16); return vld1q_s32(v); }
static float one(U b) { float v; memcpy(&v, &b, 4); return v; }
static Q out(float32x4_t v) { Q q; float n[4]; vst1q_f32(n, v); memcpy(&q, n, 16); return q; }
static Q out(int32x4_t v) { return out(vreinterpretq_f32_s32(v)); }
static Q outU(uint32x4_t v) { return {{vgetq_lane_u32(v, 0), vgetq_lane_u32(v, 1), vgetq_lane_u32(v, 2), vgetq_lane_u32(v, 3)}}; }
static Q outF(float v) { Q q = {}; memcpy(&q, &v, 4); return q; }

struct Operation { const char *name; void (*all)(const Q *a, const Q *b, Q *r, size_t n); uint64_t expected; };
#define OP(name, expression, sum) {name, [](const Q *pa, const Q *pb, Q *r, size_t n) __attribute__((noinline)) { for (size_t i = 0; i < n; i++) { const Q &a = pa[i], &b = pb[i]; (void)b; r[i] = expression; } }, sum}

static const Operation operations[] = {
    OP("vaddq_f32", (out(vaddq_f32(f(a), f(b)))), 0x1d1089289c08df06),
    OP("vsubq_f32", (out(vsubq_f32(f(a), f(b)))), 0xf3344560e2a103f3),
    OP("vmulq_f32", (out(vmulq_f32(f(a), f(b)))), 0x5183e4c86251e483),
    OP("vmaxq_f32", (out(vmaxq_f32(f(a), f(b)))), 0xd860e524f7dcd703),
    OP("vminq_f32", (out(vminq_f32(f(a), f(b)))), 0x94698d5aac8e3c87),
    OP("vmulq_n_f32", (out(vmulq_n_f32(f(a), one(b.w[0])))), 0x34587e56f0f210ae),
    OP("vmulq_laneq_f32 0", (out(vmulq_laneq_f32(f(a), f(b), 0))), 0x34587e56f0f210ae),
    OP("vmulq_laneq_f32 1", (out(vmulq_laneq_f32(f(a), f(b), 1))), 0xa94fb78f7bd8be14),
    OP("vmulq_laneq_f32 2", (out(vmulq_laneq_f32(f(a), f(b), 2))), 0xa63bb51b85d57e13),
    OP("vmulq_laneq_f32 3", (out(vmulq_laneq_f32(f(a), f(b), 3))), 0x37b47a0a3e5a80b1),
    OP("vcgtq_f32", (outU(vcgtq_f32(f(a), f(b)))), 0x3eb4841f1e7ae749),
    OP("vcltq_f32", (outU(vcltq_f32(f(a), f(b)))), 0x3f654b1068dc7df0),
    OP("vnegq_f32", (out(vnegq_f32(f(a)))), 0xfa46ce9f2eddf408),
    OP("vabsq_f32", (out(vabsq_f32(f(a)))), 0x2d4392c00912dbf9),
    OP("vmaxvq_f32", (outF(vmaxvq_f32(f(a)))), 0xfa3cb718e11889d0),
    OP("vmaxvq_f32 b", (outF(vmaxvq_f32(f({{a.w[3], b.w[0], b.w[3], a.w[1]}})))), 0xd3686b70adbaf491),
    OP("vcvtq_f32_s32", (out(vcvtq_f32_s32(s(a)))), 0x6bd3144eb2b658ce),
    OP("vcvtq_s32_f32", (out(vcvtq_s32_f32(f(a)))), 0xa77a177d83e3263f),
    OP("vcvtq_n_s32_f32 1", (out(vcvtq_n_s32_f32(f(a), 1))), 0x159745c939860ca4),
    OP("vcvtq_n_s32_f32 4", (out(vcvtq_n_s32_f32(f(a), 4))), 0x16b4abec22efaf31),
    OP("vcvtq_n_s32_f32 12", (out(vcvtq_n_s32_f32(f(a), 12))), 0x209c9b00a8de9b38),
    OP("vcvtq_n_s32_f32 15", (out(vcvtq_n_s32_f32(f(a), 15))), 0xfa219dcc5d29ebcb),
    OP("vcvtq_n_s32_f32 31", (out(vcvtq_n_s32_f32(f(a), 31))), 0xa0ee33f9f39ebe12),
    OP("vcvtq_n_s32_f32 32", (out(vcvtq_n_s32_f32(f(a), 32))), 0x5e009e991408e223),
    OP("vdupq_laneq_f32 0", (out(vdupq_laneq_f32(f(a), 0))), 0xa11ba99d65d38dd8),
    OP("vdupq_laneq_f32 1", (out(vdupq_laneq_f32(f(a), 1))), 0xfb918f68892d2077),
    OP("vdupq_laneq_f32 2", (out(vdupq_laneq_f32(f(a), 2))), 0x9daa42b55c3ed3bd),
    OP("vdupq_laneq_f32 3", (out(vdupq_laneq_f32(f(a), 3))), 0x42e854c9cebde254),
    OP("vextq_f32 0", (out(vextq_f32(f(a), f(b), 0))), 0xfca41292cb269bdd),
    OP("vextq_f32 1", (out(vextq_f32(f(a), f(b), 1))), 0x989a0e8cc18394d0),
    OP("vextq_f32 2", (out(vextq_f32(f(a), f(b), 2))), 0x8c07ea1c2c1c328c),
    OP("vextq_f32 3", (out(vextq_f32(f(a), f(b), 3))), 0xef2fddffe6ab0f1e),
    OP("vdupq_n_f32", (out(vdupq_n_f32(one(a.w[0])))), 0xa11ba99d65d38dd8),
    OP("vgetq_lane_f32 0", (outF(vgetq_lane_f32(f(a), 0))), 0xa2ec7696ea08d2a4),
    OP("vgetq_lane_f32 1", (outF(vgetq_lane_f32(f(a), 1))), 0xce4714a8c22e9372),
    OP("vgetq_lane_f32 2", (outF(vgetq_lane_f32(f(a), 2))), 0x5311fd72e044e08a),
    OP("vgetq_lane_f32 3", (outF(vgetq_lane_f32(f(a), 3))), 0x639eb4e93d633c21),
    OP("vgetq_lane_s32 0", (Q{{U(vgetq_lane_s32(s(a), 0))}}), 0xa2ec7696ea08d2a4),
    OP("vgetq_lane_s32 1", (Q{{U(vgetq_lane_s32(s(a), 1))}}), 0xce4714a8c22e9372),
    OP("vgetq_lane_s32 2", (Q{{U(vgetq_lane_s32(s(a), 2))}}), 0x5311fd72e044e08a),
    OP("vgetq_lane_s32 3", (Q{{U(vgetq_lane_s32(s(a), 3))}}), 0x639eb4e93d633c21),
    OP("vsetq_lane_f32 0", (out(vsetq_lane_f32(one(b.w[1]), f(a), 0))), 0x198189d2569e74c0),
    OP("vsetq_lane_f32 1", (out(vsetq_lane_f32(one(b.w[1]), f(a), 1))), 0xa492bb3cc6ba9f9f),
    OP("vsetq_lane_f32 2", (out(vsetq_lane_f32(one(b.w[1]), f(a), 2))), 0x9d04cfb97d1e7bb4),
    OP("vsetq_lane_f32 3", (out(vsetq_lane_f32(one(b.w[1]), f(a), 3))), 0x142dbc5a3aa56b1c),
    OP("vsetq_lane_s32 0", (out(vsetq_lane_s32(int32_t(b.w[1]), s(a), 0))), 0x198189d2569e74c0),
    OP("vsetq_lane_s32 1", (out(vsetq_lane_s32(int32_t(b.w[1]), s(a), 1))), 0xa492bb3cc6ba9f9f),
    OP("vsetq_lane_s32 2", (out(vsetq_lane_s32(int32_t(b.w[1]), s(a), 2))), 0x9d04cfb97d1e7bb4),
    OP("vsetq_lane_s32 3", (out(vsetq_lane_s32(int32_t(b.w[1]), s(a), 3))), 0x142dbc5a3aa56b1c),
    OP("vshrq_n_u32 1", (outU(vshrq_n_u32(vreinterpretq_u32_f32(f(a)), 1))), 0x2dc55e26e64e6f22),
    OP("vshrq_n_u32 16", (outU(vshrq_n_u32(vreinterpretq_u32_f32(f(a)), 16))), 0xbdfb204fbac968b5),
    OP("vshrq_n_u32 31", (outU(vshrq_n_u32(vreinterpretq_u32_f32(f(a)), 31))), 0x9d1949298d55b483),
    OP("vreinterpretq_s32_f32", (out(vreinterpretq_s32_f32(f(a)))), 0xfca41292cb269bdd),
    OP("vst1_f32", ([&] { Q q = b; float n[4]; memcpy(n, &q, 16); vst1_f32(n, vget_low_f32(f(a))); memcpy(&q, n, 16); return q; }()), 0x5379fb3ebebe50da),
    OP("add", (Q{{outF(render::add(one(a.w[0]), one(b.w[0]))).w[0], outF(render::add(one(a.w[1]), one(b.w[1]))).w[0]}}), 0xee1191a65a8b44ce),
    OP("times", (Q{{outF(render::times(one(a.w[0]), one(b.w[0]))).w[0], outF(render::times(one(a.w[1]), one(b.w[1]))).w[0]}}), 0x37f35a0a591f4996),
};

static std::vector<U> special()
{
    std::vector<U> v = {0x3F800000, 0x3F7FFFFF, 0x3F800001, 0x40000000, 0x3F000000, 0x3EFFFFFF, 0x3DCCCCCD, 0x40490FDB, 0x437F0000, 0x447A0000, 0x447A0001,     // ordinary ones
                        0x00000001, 0x00000002, 0x00400000, 0x007FFFFF,                             // denormals
                        0x00800000, 0x00800001, 0x00FFFFFF, 0x01000000, 0x01000001, 0x0C800000, 0x1F800000, 0x20000000, 0x5F800000, 0x60000000,        // next to them, and what gets there by a product
                        0x49008000, 0x4B000000, 0x4AFFFFFF, 0x4B7FFFFF, 0x4B800000,
                        0x4CFFFFFF, 0x4D000000, 0x4D000001, 0x4EFFFFFF, 0x4F000000, 0x4F000001, 0x4F7FFFFF, 0x4F800000, 0x2F000000, 0x2E800000,         // the limits of integers, also shifted
                        0x7F7FFFFF, 0x7F7FFFFE, 0x7F000000, 0x7EFFFFFF, 0x7F800000,                 // the largest, infinity
                        0x7F800001, 0x7FA55555, 0x7FBFFFFF, 0x7FC00000, 0x7FC00001, 0x7FD23456, 0x7FFFFFFF, 0};        // no numbers: three signalling ones, four quiet ones
    for (size_t i = 0, n = v.size(); i < n; i++) v.push_back(v[i] | 0x80000000);
    return v;
}

int main(int argc, char **argv)
{
    std::vector<Q> a, b;
    const std::vector<U> v = special();
    const size_t n = v.size();
    for (size_t i = 0; i < n; i++)              // every pair, in every lane; the lanes of one vector differ
        for (size_t k = 0; k < n; k++) {
            Q x, y;
            for (size_t l = 0; l < 4; l++) x.w[l] = v[(i + l * 7) % n], y.w[l] = v[(k + l * 13) % n];
            a.push_back(x), b.push_back(y);
        }
    const size_t specials = a.size();
    uint64_t state = 0x9E3779B97F4A7C15ull;
    auto random = [&] { state ^= state << 13, state ^= state >> 7, state ^= state << 17; return U(state * 0x2545F4914F6CDD1Dull >> 32); };
    for (int i = 0; i < 2000000; i++) {
        Q x, y;
        for (U &w : x.w) w = random();
        for (U &w : y.w) w = random();
        switch (i & 3) {
        case 1: for (int l = 0; l < 4; l++) y.w[l] = (x.w[l] & 0x7F800000) + (y.w[l] & 0x81FFFFFF); break;              // of about the same size
        case 2: for (int l = 0; l < 4; l++) x.w[l] = (x.w[l] & 0x8FFFFFFF) | 0x40000000, y.w[l] = (y.w[l] & 0x87FFFFFF) | 0x38000000; break;             // moderate
        case 3: for (int l = 0; l < 4; l++) y.w[l] = (0x7F000000 - (x.w[l] & 0x7F800000)) ^ (y.w[l] & 0x80FFFFFF); break;             // a product near 1
        }
        a.push_back(x), b.push_back(y);
    }
    std::vector<Q> r(a.size());
    int wrong = 0;
    for (const Operation &o : operations) {
        {
            render::Numbers numbers;
            o.all(a.data(), b.data(), r.data(), a.size());
        }
        if (argc > 1) {
            if (!strcmp(argv[1], o.name))
                for (size_t i = 0; i < specials; i++)
                    printf("%08x %08x %08x %08x . %08x %08x %08x %08x = %08x %08x %08x %08x\n", a[i].w[0], a[i].w[1], a[i].w[2], a[i].w[3], b[i].w[0], b[i].w[1], b[i].w[2], b[i].w[3], r[i].w[0], r[i].w[1], r[i].w[2], r[i].w[3]);
            continue;
        }
        uint64_t sum = 0xCBF29CE484222325ull;
        for (const Q &q : r)
            for (U w : q.w) sum = (sum ^ w) * 0x100000001B3ull, sum ^= sum >> 29;
        const bool ok = sum == o.expected;
        printf("%s  %-24s %016llx\n", ok ? "pass" : "FAIL", o.name, (unsigned long long)sum);
        wrong += !ok;
    }
    if (argc < 2) printf("%s: %zu vectors each, %d of %zu operations differ\n", wrong ? "FAILED" : "ALL PASSED", a.size(), wrong, sizeof operations / sizeof *operations);
    return wrong != 0;
}
