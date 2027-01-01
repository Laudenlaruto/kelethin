#include "ee.h"
#include <string>
#include <unordered_map>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>

// ---- floats: every operation is a function, so that the rounding mode in force is the one it needs
namespace {
inline float clamp(float v)
{
    uint32_t b; memcpy(&b, &v, 4);
    if ((b & 0x7F800000) == 0x7F800000) { b = (b & 0x80000000) | 0x7F7FFFFF; memcpy(&v, &b, 4); }
    return v;
}
#if defined(__aarch64__)
const uint64_t FZ = 1ull << 24, RZ = 3ull << 22;
inline uint64_t mode() { uint64_t m; asm volatile("mrs %0, fpcr" : "=r"(m)); return m; }
inline void mode(uint64_t m) { asm volatile("msr fpcr, %0\n\tisb" : : "r"(m)); }
#define OP2(name, ins) inline float name(float a, float b) { float r; asm volatile(ins " %s0, %s1, %s2" : "=w"(r) : "w"(a), "w"(b)); return clamp(r); }
OP2(add, "fadd") OP2(sub, "fsub") OP2(mul, "fmul") OP2(div0, "fdiv")
inline float sqrt0(float a) { float r; asm volatile("fsqrt %s0, %s1" : "=w"(r) : "w"(a)); return r; }
inline float whole(int32_t n) { float v; asm volatile("scvtf %s0, %w1" : "=w"(v) : "r"(n)); return v; }
#elif defined(__x86_64__)
// What ARM's processor answers, with SSE. FZ: nothing near zero comes out (8000) or goes in (40), and no exceptions (1F80). A quotient that is rounded to nearest cannot come so close
// to the smallest number that the two processors would disagree about it.
const uint64_t FZ = 0x9FC0, RZ = 0x6000;
inline uint64_t mode() { uint32_t m; asm volatile("stmxcsr %0" : "=m"(m)); return m & ~0x3Fu; }
inline void mode(uint64_t m) { uint32_t n = uint32_t(m); asm volatile("ldmxcsr %0" : : "m"(n)); }
// A result that is no number (an infinity minus itself, 0 / 0) has the sign of the first operand that is none itself (signalling ones before quiet ones); a new one has none, here it would be negative.
inline float ordered(float r, float a, float b)
{
    if (__builtin_expect(r == r, 1)) return r;
    uint32_t x, y;
    memcpy(&x, &a, 4); memcpy(&y, &b, 4);
    auto none = [](uint32_t n) { return (n & 0x7FFFFFFF) > 0x7F800000; };
    auto loud = [&](uint32_t n) { return none(n) && !(n & 0x400000); };
    const uint32_t n = loud(x) ? x : loud(y) ? y : none(x) ? x : none(y) ? y : 0x7FC00000;
    memcpy(&r, &n, 4);
    return r;
}
#define OP2(name, ins) inline float name(float a, float b) { float r = a; asm volatile(ins " %1, %0" : "+x"(r) : "x"(b)); return clamp(ordered(r, a, b)); }
OP2(add, "addss") OP2(sub, "subss") OP2(mul, "mulss") OP2(div0, "divss")
inline float sqrt0(float a) { float r; asm volatile("sqrtss %1, %0" : "=x"(r) : "x"(a)); return r; }
inline float whole(int32_t n) { float v; asm volatile("xorps %0, %0\n\tcvtsi2ssl %1, %0" : "=x"(v) : "r"(n)); return v; }
#else
#error "ee.cpp: this processor's way of calculating is not written yet"
#endif
inline float divn(float a, float b) { uint64_t m = mode(); mode(EE::cutDivision ? FZ | RZ : FZ); float r = div0(a, b); mode(m); return r; }
inline float sqrtn(float a) { uint64_t m = mode(); mode(FZ); float r = sqrt0(fabsf(a)); mode(m); return r; }
inline uint32_t bits(float v) { uint32_t b; memcpy(&b, &v, 4); return b; }
inline float real(uint32_t b) { float v; memcpy(&v, &b, 4); return v; }
}

bool EE::cutDivision = false;

static std::unordered_map<std::string, uint32_t> names;      // of functions and variables

EE::EE(const char *elf)
{
    mem = (uint8_t *)calloc(1, 0x4000000 + 0x10000);      // the EE's 32 MB, and as much again for what the other processor (IOP) has
    memset(special, 0, sizeof special);
    FILE *fp = fopen(elf, "rb");
    if (!fp) { perror(elf); exit(1); }
    uint8_t h[52]; uint32_t ph, w[8]; uint16_t n;
    if (fread(h, 52, 1, fp) != 1) exit(1);
    memcpy(&ph, h + 28, 4); memcpy(&n, h + 44, 2);
    for (int i = 0; i < n; i++) {
        fseek(fp, ph + 32 * i, SEEK_SET);
        if (fread(w, 32, 1, fp) != 1) exit(1);
        if (w[0] != 1 || !w[4]) continue;
        fseek(fp, w[1], SEEK_SET);
        if (fread(mem + w[2], w[4], 1, fp) != 1) exit(1);
    }
    fclose(fp);
    path = strdup(elf);
    error = 0;
}

void EE::instead(const char *function, std::function<void(EE &)> what)
{
    if (uint32_t a = find(function)) hooks[a] = what;
    else { fprintf(stderr, "%s is not in the executable\n", function); exit(1); }
}

std::string EE::text(uint32_t a)
{
    std::string s;
    while (char c = at<char>(a++)) s += c;
    return s;
}

uint32_t EE::find(const char *name) const
{
    if (names.empty()) {
        FILE *fp = fopen(path, "rb");
        std::vector<char> file;
        char block[65536];
        for (size_t n; fp && (n = fread(block, 1, sizeof block, fp)) > 0;) file.insert(file.end(), block, block + n);
        if (fp) fclose(fp);
        auto word = [&](size_t a) { uint32_t w = 0; if (a + 4 <= file.size()) memcpy(&w, &file[a], 4); return w; };
        uint32_t table = word(32), count = word(48) & 0xFFFF;
        for (uint32_t i = 0; i < count; i++) {
            uint32_t s = table + i * 40;
            if (word(s + 4) != 2) continue;                         // the symbol table
            uint32_t text = word(table + word(s + 24) * 40 + 16);
            for (uint32_t a = word(s + 16), end = a + word(s + 20); a < end; a += 16)
                if (word(a) && (word(a + 12) >> 16) && text + word(a) < file.size()) names.emplace(&file[text + word(a)], word(a + 4));
        }
    }
    auto i = names.find(name);
    return i == names.end() ? 0 : i->second;
}

void EE::call(uint32_t start, const uint64_t *ints, int nints, const float *floats, int nfloats)
{
    uint64_t saved = outside = mode();
    mode(FZ | RZ);
    memset(r, 0, sizeof r); memset(f, 0, sizeof f); memset(vf, 0, sizeof vf); memset(acc, 0, sizeof acc); memset(vuData, 0, sizeof vuData); memset(vi, 0, sizeof vi); vuI = 0;
    hi = lo = hi1 = lo1 = 0; cond = false; q = 0; error = 0; vf[0][3] = 1.0f;
    for (int i = 0; i < nints; i++) r[4 + i].lo = ints[i];
    for (int i = 0; i < nfloats; i++) f[12 + i] = floats[i];
    r[28].lo = 0x4879F0; r[29].lo = 0x3F00000; r[31].lo = 0x10;     // 0x10: back out of the call
    pc = start;
    uint32_t next = pc + 4;
    steps = 0;
    go(next);
    mode(saved);
}

void EE::go(uint32_t &next)
{
    const uint64_t saved = outside;
    for (; pc != 0x10 && !error && !asleep; steps++) {
        if (steps > limit) { stop("too many steps"); break; }
        if (pc < 0x100000 && pc != 0x10) { stop("jump to nowhere"); break; }
        if (pc == 0x2DD640) { r[2].lo = 0; pc = (uint32_t)r[31].lo; next = pc + 4; continue; }     // DIntr: interrupts were off
        if (!hooks.empty())
            if (auto h = hooks.find(pc); h != hooks.end()) {
                last = pc;
                uint64_t back = r[31].lo;
                mode(saved);
                h->second(*this);
                mode(FZ | RZ);
                pc = (uint32_t)back, next = pc + 4;
                continue;
            }
        uint32_t here = last = pc, after = next + 4;
        bool skip = false;
        step(at<uint32_t>(here), after, skip);
        r[0].lo = r[0].hi = 0;
        pc = next; next = after;
        if (skip) { pc = next; next = pc + 4; }                    // a likely branch not taken: its delay slot does not run
    }
    if (error) {
        // the functions on the way there: what looks like a return address on the stack
        std::string way;
        auto name = [&](uint32_t a) { uint32_t best = 0; std::string n; find("main"); for (auto &[k, v] : names) if (v <= a && v > best && a - v < 0x8000) best = v, n = k; return n; };
        way = name(last) + " < " + name((uint32_t)r[31].lo);
        int n = 0;
        for (uint32_t s = (uint32_t)r[29].lo & ~7u; s < 0x3F00000 && n < 10; s += 8)
            if (uint32_t a = at<uint32_t>(s); a > 0x100000 && a < 0x31F438 && !(a & 3) && at<uint32_t>(a - 8) >> 26 == 3)
                way += " < " + name(a), n++;
        fprintf(stderr, "  %s at %08x: %08x  %s\n", error, last, at<uint32_t>(last), way.c_str());
    }
}

// The memory that is not main memory. Nobody is behind the registers but what stored() does; a register reads as what was written last.
uint8_t *EE::device(uint32_t a)
{
    if (a >> 28 == 7)
        return special + (a & 0x3FFF);                                      // the scratchpad
    if (a >> 24 == 0x11)
        return special + 0x4000 + 0x10000 + (a & 0xFFFF);
    if (a >> 24 == 0x12)
        return special + 0x4000 + 0x20000 + (a & 0x1FFF);
    return special + 0x4000 + (a & 0xFFFF);
}

void EE::stored(uint32_t a)
{
    if (a == 0x1000D000 && at<uint32_t>(a) & 0x100) {                       // from the scratchpad to memory, which is over at once
        const uint32_t to = at<uint32_t>(0x1000D010), from = at<uint32_t>(0x1000D080), n = at<uint32_t>(0x1000D020) & 0xFFFF;
        for (uint32_t i = 0; i < n * 16; i++)
            at<uint8_t>(to + i) = at<uint8_t>(0x70000000 | ((from + i) & 0x3FFF));
        at<uint32_t>(0x1000D010) = to + n * 16;
        at<uint32_t>(0x1000D080) = from + n * 16;
        at<uint32_t>(0x1000D020) = 0;
        at<uint32_t>(a) &= ~0x100u;
        status |= 1 << 8;
    }
    if (a == 0x1000E010)                                                    // a one written there clears the bit
        status &= ~(at<uint32_t>(a) & 0x3FF);
    at<uint32_t>(0x1000E010) = status;
}

void EE::wake(Thread &t)
{
    Thread me;
    auto keep = [&](Thread &x) {
        memcpy(x.r, r, sizeof r), memcpy(x.f, f, sizeof f), memcpy(x.vf, vf, sizeof vf), memcpy(x.acc, acc, sizeof acc), memcpy(x.vi, vi, sizeof vi);
        x.hi = hi, x.lo = lo, x.hi1 = hi1, x.lo1 = lo1, x.q = q, x.cond = cond, x.pc = pc;
    };
    auto take = [&](const Thread &x) {
        memcpy(r, x.r, sizeof r), memcpy(f, x.f, sizeof f), memcpy(vf, x.vf, sizeof vf), memcpy(acc, x.acc, sizeof acc), memcpy(vi, x.vi, sizeof vi);
        hi = x.hi, lo = x.lo, hi1 = x.hi1, lo1 = x.lo1, q = x.q, cond = x.cond, pc = x.pc;
    };
    keep(me);
    take(t);
    uint32_t next = t.next;
    const uint64_t saved = mode();
    mode(FZ | RZ);
    go(next);
    mode(saved);
    t.next = next;
    keep(t);
    asleep = false;
    take(me);
}

void EE::step(uint32_t op, uint32_t &next, bool &skip)
{
    const int rs = op >> 21 & 31, rt = op >> 16 & 31, rd = op >> 11 & 31, sa = op >> 6 & 31;
    const int64_t imm = (int16_t)op;
    const uint64_t S = r[rs].lo, T = r[rt].lo;
    const uint32_t ea = (uint32_t)(S + imm);
    #define SX(v) ((uint64_t)(int64_t)(int32_t)(v))
    #define D(v) do { r[rd].lo = (v); return; } while (0)
    #define I(v) do { r[rt].lo = (v); return; } while (0)
    #define BR(c, likely) do { if (c) next = pc + 4 + (int32_t)(imm * 4); else if (likely) skip = true; return; } while (0)
    switch (op >> 26) {
    case 0:
        switch (op & 63) {
        case 0x00: D(SX((uint32_t)T << sa));
        case 0x02: D(SX((uint32_t)T >> sa));
        case 0x03: D(SX((int32_t)T >> sa));
        case 0x04: D(SX((uint32_t)T << (S & 31)));
        case 0x06: D(SX((uint32_t)T >> (S & 31)));
        case 0x07: D(SX((int32_t)T >> (S & 31)));
        case 0x08: next = (uint32_t)S; return;
        case 0x09: next = (uint32_t)S; D(SX(pc + 8));
        case 0x0A: if (!T) D(S); return;
        case 0x0B: if (T) D(S); return;
        case 0x0F: return;                                          // sync
        case 0x10: D(hi);
        case 0x12: D(lo);
        case 0x11: hi = S; return;
        case 0x13: lo = S; return;
        case 0x14: D(T << (S & 63));
        case 0x16: D(T >> (S & 63));
        case 0x17: D((uint64_t)((int64_t)T >> (S & 63)));
        case 0x18: { int64_t p = (int64_t)(int32_t)S * (int32_t)T; lo = SX(p); hi = SX(p >> 32); D(lo); }
        case 0x19: { uint64_t p = (uint64_t)(uint32_t)S * (uint32_t)T; lo = SX(p); hi = SX(p >> 32); D(lo); }
        case 0x1A: if ((int32_t)T) { lo = SX((int64_t)(int32_t)S / (int32_t)T); hi = SX((int64_t)(int32_t)S % (int32_t)T); } else hi = SX(S), lo = (int32_t)S < 0 ? 1 : ~0ull; return;     // by 0: what the processor leaves
        case 0x1B: if ((uint32_t)T) { lo = SX((uint32_t)S / (uint32_t)T); hi = SX((uint32_t)S % (uint32_t)T); } else hi = SX(S), lo = ~0ull; return;
        case 0x20: case 0x21: D(SX(S + T));
        case 0x22: case 0x23: D(SX(S - T));
        case 0x24: D(S & T);
        case 0x25: D(S | T);
        case 0x26: D(S ^ T);
        case 0x27: D(~(S | T));
        case 0x2A: D((int64_t)S < (int64_t)T);
        case 0x2B: D(S < T);
        case 0x2C: case 0x2D: D(S + T);
        case 0x2E: case 0x2F: D(S - T);
        case 0x38: D(T << sa);
        case 0x3A: D(T >> sa);
        case 0x3B: D((uint64_t)((int64_t)T >> sa));
        case 0x3C: D(T << (sa + 32));
        case 0x3E: D(T >> (sa + 32));
        case 0x3F: D((uint64_t)((int64_t)T >> (sa + 32)));
        case 0x0D: stop("break"); return;
        }
        break;
    case 1:
        switch (rt) {
        case 0: BR((int64_t)S < 0, false);
        case 1: BR((int64_t)S >= 0, false);
        case 2: BR((int64_t)S < 0, true);
        case 3: BR((int64_t)S >= 0, true);
        case 0x18: shift = ((uint32_t)S ^ op) & 15; return;         // mtsab
        case 0x19: shift = (((uint32_t)S ^ op) & 7) * 2; return;    // mtsah
        }
        break;
    case 2: next = (pc & 0xF0000000) | (op & 0x3FFFFFF) << 2; return;
    case 3: r[31].lo = pc + 8; next = (pc & 0xF0000000) | (op & 0x3FFFFFF) << 2; return;
    case 4: BR(S == T, false);
    case 5: BR(S != T, false);
    case 6: BR((int64_t)S <= 0, false);
    case 7: BR((int64_t)S > 0, false);
    case 0x14: BR(S == T, true);
    case 0x15: BR(S != T, true);
    case 0x16: BR((int64_t)S <= 0, true);
    case 0x17: BR((int64_t)S > 0, true);
    case 8: case 9: I(SX(S + imm));
    case 0x0A: I((int64_t)S < imm);
    case 0x0B: I(S < (uint64_t)imm);
    case 0x0C: I(S & (uint16_t)op);
    case 0x0D: I(S | (uint16_t)op);
    case 0x0E: I(S ^ (uint16_t)op);
    case 0x0F: I(SX((uint32_t)op << 16));
    case 0x18: case 0x19: I(S + imm);
    case 0x20: I((uint64_t)(int64_t)at<int8_t>(ea));
    case 0x21: I((uint64_t)(int64_t)at<int16_t>(ea));
    case 0x23: I((uint64_t)(int64_t)at<int32_t>(ea));
    case 0x24: I(at<uint8_t>(ea));
    case 0x25: I(at<uint16_t>(ea));
    case 0x27: I(at<uint32_t>(ea));
    case 0x37: I(at<uint64_t>(ea));
    case 0x28: at<uint8_t>(ea) = (uint8_t)T; return;
    case 0x29: at<uint16_t>(ea) = (uint16_t)T; return;
    case 0x2B: at<uint32_t>(ea) = (uint32_t)T; if (ea >> 28 == 1) stored(ea); return;
    case 0x3F: at<uint64_t>(ea) = T; return;
    case 0x1A: { int s = (ea & 7) * 8; uint64_t m = at<uint64_t>(ea & ~7u); I((T & ((1ull << (56 - s)) - 1)) | m << (56 - s)); }       // ldl
    case 0x1B: { int s = (ea & 7) * 8; uint64_t m = at<uint64_t>(ea & ~7u); I(s ? (T & ~(~0ull >> s)) | m >> s : m); }                  // ldr
    case 0x2C: { int n = (ea & 7) + 1; for (int i = 0; i < n; i++) at<uint8_t>((ea & ~7u) + i) = (uint8_t)(T >> 8 * (8 - n + i)); return; }    // sdl
    case 0x2D: { int n = 8 - (ea & 7); for (int i = 0; i < n; i++) at<uint8_t>(ea + i) = (uint8_t)(T >> 8 * i); return; }                      // sdr
    case 0x22: { int s = (ea & 3) * 8; uint32_t m = at<uint32_t>(ea & ~3u); I(SX((uint32_t)(m << (24 - s)) | ((uint32_t)T & ((1u << (24 - s)) - 1)))); }      // lwl
    case 0x26: { int s = (ea & 3) * 8; uint32_t m = at<uint32_t>(ea & ~3u); I(SX(s ? m >> s | ((uint32_t)T & ~(~0u >> s)) : m)); }                              // lwr
    case 0x2A: { int n = (ea & 3) + 1; for (int i = 0; i < n; i++) at<uint8_t>((ea & ~3u) + i) = (uint8_t)(T >> 8 * (4 - n + i)); return; }                     // swl
    case 0x2E: { int n = 4 - (ea & 3); for (int i = 0; i < n; i++) at<uint8_t>(ea + i) = (uint8_t)(T >> 8 * i); return; }                                       // swr
    case 0x1E: r[rt] = at<Reg>(ea & ~15u); return;
    case 0x1F: at<Reg>(ea & ~15u) = r[rt]; return;
    case 0x31: f[rt] = at<float>(ea); return;
    case 0x39: at<float>(ea) = f[rt]; return;
    case 0x36: memcpy(vf[rt], &at<uint8_t>(ea & ~15u), 16); vf[0][0] = vf[0][1] = vf[0][2] = 0; vf[0][3] = 1; return;
    case 0x3E: memcpy(&at<uint8_t>(ea & ~15u), vf[rt], 16); return;
    case 0x1C:                                                      // the second multiplier, and multiply-add
        switch (op & 63) {
        case 0x00: { int64_t p = (int64_t)(int32_t)S * (int32_t)T + (int64_t)((hi << 32) | (uint32_t)lo); lo = SX(p); hi = SX(p >> 32); D(lo); }
        case 0x01: { uint64_t p = (uint64_t)(uint32_t)S * (uint32_t)T + ((hi << 32) | (uint32_t)lo); lo = SX(p); hi = SX(p >> 32); D(lo); }
        case 0x18: { int64_t p = (int64_t)(int32_t)S * (int32_t)T; lo1 = SX(p); hi1 = SX(p >> 32); D(lo1); }
        case 0x19: { uint64_t p = (uint64_t)(uint32_t)S * (uint32_t)T; lo1 = SX(p); hi1 = SX(p >> 32); D(lo1); }
        case 0x1A: if ((int32_t)T) { lo1 = SX((int64_t)(int32_t)S / (int32_t)T); hi1 = SX((int64_t)(int32_t)S % (int32_t)T); } else hi1 = SX(S), lo1 = (int32_t)S < 0 ? 1 : ~0ull; return;
        case 0x1B: if ((uint32_t)T) { lo1 = SX((uint32_t)S / (uint32_t)T); hi1 = SX((uint32_t)S % (uint32_t)T); } else hi1 = SX(S), lo1 = ~0ull; return;
        case 0x20: { int64_t p = (int64_t)(int32_t)S * (int32_t)T + (int64_t)((hi1 << 32) | (uint32_t)lo1); lo1 = SX(p); hi1 = SX(p >> 32); D(lo1); }
        case 0x21: { uint64_t p = (uint64_t)(uint32_t)S * (uint32_t)T + ((hi1 << 32) | (uint32_t)lo1); lo1 = SX(p); hi1 = SX(p >> 32); D(lo1); }
        case 0x04: {                                                // plzcw: how many bits at the top are like the first, less one
            auto n = [](uint32_t v) { if ((int32_t)v < 0) v = ~v; return (uint64_t)(v ? __builtin_clz(v) - 1 : 31); };
            D(n((uint32_t)S) | n((uint32_t)(S >> 32)) << 32);
        }
        case 0x11: hi1 = S; return;
        case 0x13: lo1 = S; return;
        case 0x10: D(hi1);
        case 0x12: D(lo1);
        case 0x3F: {                                                // psraw
            const Reg B = r[rt];
            if (rd) for (int i = 0; i < 4; i++) ((int32_t *)&r[rd])[i] = ((const int32_t *)&B)[i] >> sa;
            return;
        }
        case 0x34: { const Reg B = r[rt]; if (rd) for (int i = 0; i < 8; i++) ((int16_t *)&r[rd])[i] = int16_t(((const uint16_t *)&B)[i] << (sa & 15)); return; }     // psllh
        case 0x37: { const Reg B = r[rt]; if (rd) for (int i = 0; i < 8; i++) ((int16_t *)&r[rd])[i] = int16_t(((const int16_t *)&B)[i] >> (sa & 15)); return; }      // psrah
        case 0x08: case 0x09: case 0x28: case 0x29: {                          // 128 bits at once: what the C library's string functions use
            const Reg A = r[rs], B = r[rt];
            Reg v = r[rd];
            uint8_t *o = (uint8_t *)&v;
            switch ((op & 63) << 8 | sa) {
            case 0x0801: for (int i = 0; i < 4; i++) ((uint32_t *)o)[i] = ((const uint32_t *)&A)[i] - ((const uint32_t *)&B)[i]; break;     // psubw
            case 0x0809: for (int i = 0; i < 16; i++) o[i] = ((const uint8_t *)&A)[i] - ((const uint8_t *)&B)[i]; break;                    // psubb
            case 0x0802: for (int i = 0; i < 4; i++) ((uint32_t *)o)[i] = ((const int32_t *)&A)[i] > ((const int32_t *)&B)[i] ? ~0u : 0; break;             // pcgtw
            case 0x0812: for (int i = 0; i < 2; i++) ((uint32_t *)o)[2 * i] = ((const uint32_t *)&B)[i], ((uint32_t *)o)[2 * i + 1] = ((const uint32_t *)&A)[i]; break;     // pextlw
            case 0x081B: for (int i = 0; i < 8; i++) o[i] = ((const uint8_t *)&B)[2 * i], o[i + 8] = ((const uint8_t *)&A)[2 * i]; break;                   // ppacb
            case 0x0814: case 0x0815: for (int i = 0; i < 8; i++) {                                                                                         // paddsh, psubsh
                const int x = ((const int16_t *)&A)[i], y = ((const int16_t *)&B)[i], s = sa == 0x14 ? x + y : x - y;
                ((int16_t *)o)[i] = int16_t(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
            } break;
            case 0x281B: { uint8_t both[32]; memcpy(both, &B, 16), memcpy(both + 16, &A, 16); memcpy(o, both + (shift & 15), 16); } break;                    // qfsrv
            case 0x0816: for (int i = 0; i < 4; i++) ((uint32_t *)o)[i] = ((const uint16_t *)&B)[i] | uint32_t(((const uint16_t *)&A)[i]) << 16; break;     // pextlh
            case 0x0817: for (int i = 0; i < 4; i++) ((uint16_t *)o)[i] = ((const uint16_t *)&B)[2 * i], ((uint16_t *)o)[i + 4] = ((const uint16_t *)&A)[2 * i]; break;     // ppach
            case 0x090E: v = { B.lo, A.lo }; break;                                                                                         // pcpyld
            case 0x0912: v = { A.lo & B.lo, A.hi & B.hi }; break;                                                                           // pand
            case 0x0913: v = { A.lo ^ B.lo, A.hi ^ B.hi }; break;                                                                           // pxor
            case 0x290E: v = { A.hi, B.hi }; break;                                                                                         // pcpyud
            case 0x2912: v = { A.lo | B.lo, A.hi | B.hi }; break;                                                                           // por
            case 0x2913: v = { ~(A.lo | B.lo), ~(A.hi | B.hi) }; break;                                                                     // pnor
            case 0x291B: v = { (B.lo & 0xFFFF) * 0x0001000100010001ull, (B.hi & 0xFFFF) * 0x0001000100010001ull }; break;                   // pcpyh
            default: stop("128-bit instruction not known"); return;
            }
            r[rd] = v;
            return;
        }
        }
        break;
    case 0x10: if ((op & 63) == 0x38 || (op & 63) == 0x39 || rs == 0) { if (rs == 0) I(0); return; } break;                              // ei, di, mfc0
    case 0x12: vu(op); return;
    case 0x11: {
        const int ft = rt, fs = rd, fd = sa;
        switch (rs) {
        case 0: I(SX(bits(f[fs])));
        case 4: f[fs] = real((uint32_t)T); return;
        case 8: { bool on = rt & 1; BR(cond == on, (rt & 2) != 0); }
        case 0x14:
            if ((op & 63) == 0x20) { f[fd] = whole((int32_t)bits(f[fs])); return; }
            break;
        case 0x10:
            switch (op & 63) {
            case 0x00: f[fd] = add(f[fs], f[ft]); return;
            case 0x01: f[fd] = sub(f[fs], f[ft]); return;
            case 0x02: f[fd] = mul(f[fs], f[ft]); return;
            case 0x03: f[fd] = divn(f[fs], f[ft]); return;
            case 0x04: f[fd] = sqrtn(f[ft]); return;
            case 0x05: f[fd] = real(bits(f[fs]) & 0x7FFFFFFF); return;
            case 0x06: f[fd] = f[fs]; return;
            case 0x07: f[fd] = real(bits(f[fs]) ^ 0x80000000); return;
            case 0x16: f[fd] = divn(f[fs], sqrtn(f[ft])); return;
            case 0x28: f[fd] = f[fs] > f[ft] ? f[fs] : f[ft]; return;
            case 0x29: f[fd] = f[fs] < f[ft] ? f[fs] : f[ft]; return;
            case 0x30: cond = false; return;
            case 0x32: cond = f[fs] == f[ft]; return;
            case 0x34: cond = f[fs] < f[ft]; return;
            case 0x36: cond = f[fs] <= f[ft]; return;
            case 0x0D: case 0x24: {
                float v = f[fs]; int32_t i = v >= 2147483648.0f ? 0x7FFFFFFF : v <= -2147483648.0f ? (int32_t)0x80000000 : v != v ? 0 : (int32_t)v;     // no number: what ARM makes of it
                f[fd] = real((uint32_t)i); return;
            }
            }
        }
        break;
    }
    }
    stop("instruction not known");
}

void EE::micro(uint32_t start)
{
    // loadVU0Program is a transfer to the VU0: a word that says "program" (MPG, number of instructions, where to), then the instructions
    uint32_t code = find("loadVU0Program");
    for (int k = 0; code && k < 64 && (at<uint32_t>(code) >> 24 & 0x7F) != 0x4A; k++) code += 4;
    uint32_t count = at<uint32_t>(code) >> 16 & 0xFF;
    if (!code || (at<uint32_t>(code) & 0xFFFF) || !count) { stop("no program for the VU0"); return; }
    code += 4;
    int left = -1;
    for (uint32_t pc0 = start / 8, n = 0; left && !error; n++) {
        if (pc0 >= count || n > 10000) { stop("the VU0 left its program"); return; }
        const uint32_t low = at<uint32_t>(code + 8 * pc0), up = at<uint32_t>(code + 8 * pc0 + 4);
        uint32_t next0 = pc0 + 1;
        const int ft = low >> 16 & 31, fs = low >> 11 & 31, offset = int((low & 0x7FF) ^ 0x400) - 0x400;
        // both halves see the registers as they were before
        float value[4], target[4];
        int to = -1;
        const uint32_t kind = low >> 25;
        if (up >> 31) memcpy(&vuI, &low, 4);
        else if (kind == 0) memcpy(value, vuData[(vi[fs & 15] + uint32_t(offset)) & 255], 16), to = ft;                // lq
        else if (kind == 1) { if ((low >> 21 & 15) != 15) stop("VU0 instruction not known"); memcpy(vuData[(vi[ft & 15] + uint32_t(offset)) & 255], vf[fs], 16); }    // sq
        else if (kind == 0x20) next0 = 0x10000 | (pc0 + 1 + uint32_t(offset));                                              // b
        else if ((low & 0xFFFFFFC0) >> 25 == 0x40 && (low & 0x7FF) == 0x33D) { for (int i = 0; i < 4; i++) value[i] = vf[fs][(i + 1) & 3]; to = ft; }          // mr32
        else if (low != 0x8000033C) stop("VU0 instruction not known");
        if ((low >> 21 & 15) != 15 && to >= 0) stop("VU0 instruction not known");
        memcpy(target, value, 16);
        if ((up & 0x7FF) != 0x2FF) {
            const uint32_t op = 0x4A000000 | (up & 0x1FFFFFF);
            vu(op);
        }
        if (to > 0) memcpy(vf[to], target, 16);
        if (left > 0) left--;
        if (up >> 30 & 1) left = 1;                                                                                         // the end, after one more
        static uint32_t jump = 0;
        if (jump) { pc0 = jump - 1; jump = 0; }
        else pc0 = next0 & 0x10000 ? pc0 + 1 : next0;
        if (next0 & 0x10000) jump = (next0 & 0xFFFF) + 1;
    }
}

void EE::vu(uint32_t op)
{
    const int rs = op >> 21 & 31, ft = op >> 16 & 31, fs = op >> 11 & 31, fd = op >> 6 & 31;
    if (rs == 5) { if (fs) memcpy(vf[fs], &r[ft], 16); return; }    // qmtc2
    if (rs == 1) { memcpy(&r[ft], vf[fs], 16); return; }            // qmfc2
    if (rs == 6) { if (fs && fs < 16) vi[fs] = uint32_t(r[ft].lo) & 0xFFFF; return; }     // ctc2
    if (!(op >> 25 & 1)) { stop("VU0 instruction not known"); return; }
    if ((op & 63) == 0x38) { micro((op >> 6 & 0x7FFF) * 8); return; }                   // vcallms
    const bool to[4] = { bool(op >> 24 & 1), bool(op >> 23 & 1), bool(op >> 22 & 1), bool(op >> 21 & 1) };
    float a[4], b[4], res[4];
    memcpy(a, vf[fs], 16); memcpy(b, vf[ft], 16);
    int k = op & 63;
    const bool special2 = k >= 0x3C;
    if (special2) k = (op & 3) | (op >> 4 & 0x7C);
    const float bc = b[k & 3];
    float *out = special2 ? acc : vf[fd];
    #define EACH(e) for (int i = 0; i < 4; i++) res[i] = (e)
    if (special2 && k >= 0x30) {
        if (k == 0x31) { for (int i = 0; i < 4; i++) if (to[i] && ft) vf[ft][i] = a[(i + 1) & 3]; return; }                              // vmr32
        if (k == 0x30) { for (int i = 0; i < 4; i++) if (to[i] && ft) vf[ft][i] = a[i]; return; }
        if (k == 0x38) { q = div0(a[op >> 21 & 3], b[op >> 23 & 3]); return; }
        if (k == 0x3B) return;
        stop("VU0 instruction not known"); return;
    }
    static const int cyc[4] = { 1, 2, 0, 3 }, cyc2[4] = { 2, 0, 1, 3 };
    if (k < 0x04) EACH(add(a[i], bc));
    else if (k < 0x08) EACH(sub(a[i], bc));
    else if (k < 0x0C) EACH(add(acc[i], mul(a[i], bc)));
    else if (k < 0x10) EACH(sub(acc[i], mul(a[i], bc)));
    else if (k >= 0x18 && k < 0x1C) EACH(mul(a[i], bc));
    else if (k == 0x1C) EACH(mul(a[i], q));
    else if (k == 0x1E && !special2) EACH(mul(a[i], vuI));
    else if ((k == 0x12 || k == 0x15 || k == 0x16) && special2) {                       // vitof12, vftoi4, vftoi12
        for (int i = 0; i < 4; i++) {
            if (!to[i] || !ft) continue;
            int32_t n;
            memcpy(&n, &a[i], 4);
            if (k == 0x12) vf[ft][i] = float(n) / 4096.0f;
            else { double x = double(a[i]) * (k == 0x15 ? 16 : 4096); n = x >= 2147483647.0 ? 0x7FFFFFFF : x <= -2147483648.0 ? int32_t(0x80000000) : x != x ? 0 : int32_t(x); memcpy(&vf[ft][i], &n, 4); }
        }
        return;
    }
    else if (k == 0x28) EACH(add(a[i], b[i]));
    else if (k == 0x29) EACH(add(acc[i], mul(a[i], b[i])));
    else if (k == 0x2A) EACH(mul(a[i], b[i]));
    else if (k == 0x2C) EACH(sub(a[i], b[i]));
    else if (k == 0x2D) EACH(sub(acc[i], mul(a[i], b[i])));
    else if (k == 0x2E) EACH(special2 ? mul(a[cyc[i]], b[cyc2[i]]) : sub(acc[i], mul(a[cyc[i]], b[cyc2[i]])));                            // vopmula, vopmsub
    else { stop("VU0 instruction not known"); return; }
    if (!special2 && !fd) return;
    for (int i = 0; i < 4; i++) if (to[i]) out[i] = res[i];
}
