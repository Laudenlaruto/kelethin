// Test of the vector unit 1 (vu1.cpp): small programs, put together by hand here, for the points that are easy to get wrong. With the game's executable at hand (iso/SLUS_205.65, or the
// first argument) also: every instruction of the game's own programs is known, and two of them that need no input do what they are for.
//   clang++ -std=c++20 -O2 -Wall -I. port/graphics/test_vu1.cpp port/graphics/vu1.cpp -o build/port/test_vu1 && build/port/test_vu1
#include "port/graphics/ps2draw.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>

using namespace ps2;

static int failed = 0, passed = 0;
static void check(bool ok, const char *what) { printf("%s  %s\n", ok ? "pass" : "FAIL", what); ok ? passed++ : failed++; }
static uint32_t bits(float v) { uint32_t b; memcpy(&b, &v, 4); return b; }
static float real(uint32_t b) { float v; memcpy(&v, &b, 4); return v; }

// ---- a small assembler. Fields: X Y Z W together; registers as numbers
enum { X = 8, Y = 4, Z = 2, W = 1, XYZ = 14, XYZW = 15 };
typedef uint32_t U;
const U NOP = 0x2FF, E = 1u << 30, I = 1u << 31, LNOP = 0x8000033C;
static U up(int op, int to, int fd, int fs, int ft) { return U(to) << 21 | U(ft) << 16 | U(fs) << 11 | U(fd) << 6 | U(op); }
static U up2(int op, int to, int fs, int ft) { return U(to) << 21 | U(ft) << 16 | U(fs) << 11 | U(op & 0x7C) << 4 | 0x3C | U(op & 3); }
static U low(int op, int to, int it, int is, int imm) { return U(op) << 25 | U(to) << 21 | U(it) << 16 | U(is) << 11 | (U(imm) & 0x7FF); }
static U low2(int op, int to, int it, int is) { return 0x80000000 | up2(op, to, is, it); }
static U add(int to, int fd, int fs, int ft) { return up(0x28, to, fd, fs, ft); }
static U sub(int to, int fd, int fs, int ft) { return up(0x2C, to, fd, fs, ft); }
static U mul(int to, int fd, int fs, int ft) { return up(0x2A, to, fd, fs, ft); }
static U clip(int fs, int ft) { return up2(0x1F, XYZ, fs, ft); }
static U iaddiu(int it, int is, int n) { return U(8) << 25 | U(n & 0x7800) << 10 | U(it) << 16 | U(is) << 11 | U(n & 0x7FF); }
static U iaddi(int it, int is, int n) { return 0x80000032 | U(it) << 16 | U(is) << 11 | U(n & 31) << 6; }
static U ibne(int it, int is, int off) { return low(0x29, 0, it, is, off); }
static U b(int off) { return low(0x20, 0, 0, 0, off); }
static U div(int fs, int fsf, int ft, int ftf) { return low2(0x38, ftf << 2 | fsf, ft, fs); }
static U rsqrt(int fs, int fsf, int ft, int ftf) { return low2(0x3A, ftf << 2 | fsf, ft, fs); }
static U fcand(U n) { return 0x12u << 25 | n; }
static U fsand(int it, U n) { return 0x16u << 25 | U(it) << 16 | (n & 0x800) << 10 | (n & 0x7FF); }
static U fmand(int it, int is) { return low(0x1A, 0, it, is, 0); }
const U WAITQ = low2(0x3B, 0, 0, 0), WAITP = low2(0x7B, 0, 0, 0);

struct T : Vu1 {
    int n = 0;
    T &op(U upper, U lower = LNOP) { memcpy(code + 8 * n, &lower, 4); memcpy(code + 8 * n + 4, &upper, 4); n++; return *this; }
    T &nops(int count) { while (count--) op(NOP); return *this; }
    T &at(int where) { n = where; return *this; }
    T &go(int start = 0) { op(NOP | E).op(NOP); run(start); if (!error.empty()) { printf("%s\n", error.c_str()); failed++; } return *this; }
    void set(int r, float x, float y, float z, float w) { vf[r][0] = x; vf[r][1] = y; vf[r][2] = z; vf[r][3] = w; }
    bool is(int r, float x, float y, float z, float w) const { return vf[r][0] == x && vf[r][1] == y && vf[r][2] == z && vf[r][3] == w; }
    float &mem(int q, int f) { return ((float *)data)[q * 4 + f]; }
    uint32_t word(int q, int f) const { uint32_t v; memcpy(&v, data + q * 16 + f * 4, 4); return v; }
};
#define NEW std::unique_ptr<T> keep(new T); T &t = *keep

static void registers()
{
    { NEW; t.set(1, 1, 2, 3, 4); t.set(2, 10, 20, 30, 40);
      t.op(add(XYZW, 1, 1, 2), low(1, XYZW, 0, 1, 5)).go(); check(t.mem(5, 0) == 1 && t.mem(5, 3) == 4 && t.is(1, 11, 22, 33, 44),
      "SQ beside an ADD to the same register stores the old value"); }
    { NEW; t.set(1, 1, 2, 3, 4); t.set(2, 10, 20, 30, 40);
      t.op(add(XYZW, 3, 1, 2), low2(0x30, XYZW, 1, 2)).go(); check(t.is(3, 11, 22, 33, 44) && t.is(1, 10, 20, 30, 40),
      "ADD beside a MOVE to one of its sources reads the old value"); }
    { NEW; t.set(1, 1, 2, 3, 4); t.op(add(X, 3, 1, 1), low2(0x30, XYZW, 3, 1)).go(); check(t.is(3, 2, 0, 0, 0), "both halves to the same register: the upper one counts"); }
    { NEW; t.set(1, 1, 2, 3, 4); t.op(add(XYZW, 0, 1, 1), low2(0x30, XYZW, 0, 1)).op(NOP, iaddiu(0, 0, 5)).go(); check(t.is(0, 0, 0, 0, 1) && t.vi[0] == 0, "vf0 and vi0 stay"); }
    { NEW; t.set(1, 1, 2, 3, 4); t.op(add(X | Z, 2, 1, 1)).go(); check(t.is(2, 2, 0, 6, 0), "only the fields that are named"); }
    { NEW; t.set(1, 1, 2, 3, 4); t.op(NOP, low2(0x31, XYZW, 2, 1)).go(); check(t.is(2, 2, 3, 4, 1), "MR32"); }
    { NEW; t.vi[1] = 0xFFFE; t.op(NOP, low2(0x3D, XYZW, 2, 1)).op(NOP, low2(0x3C, 1, 3, 2)).go();
      check(bits(t.vf[2][3]) == 0xFFFFFFFE && t.vi[3] == 0xFFFE, "MFIR extends the sign, MTIR takes the low half"); }
    { NEW; t.i = 2; t.op(up(0x22, X, 1, 0, 0) | I, bits(7.0f)).op(up(0x22, Y, 1, 0, 0) | I, bits(9.0f)).op(up(0x22, Z, 1, 0, 0)).go();
      check(t.is(1, 2, 7, 9, 0), "the constant of an I bit is there for the next pair"); }
}

static void arithmetic()
{
    { NEW; t.set(1, 1, 1, 3, 1); t.set(2, real(0x33FFFFFF), -real(0x30000000), 0, real(0x20000000)); t.op(add(XYZW, 3, 1, 2)).go();
      check(bits(t.vf[3][0]) == 0x3F800000 && bits(t.vf[3][1]) == 0x3F7FFFFF && bits(t.vf[3][3]) == 0x3F800000, "sums are cut off"); }
    { NEW; t.set(1, 1, -1, 0, 0); t.set(2, -1e-30f, 1e-30f, 0, 0); t.op(add(XYZW, 3, 1, 2)).go();
      check(bits(t.vf[3][0]) == 0x3F7FFFFF && bits(t.vf[3][1]) == 0xBF7FFFFF, "also where the numbers are far apart"); }
    { NEW; t.set(1, 1e30f, -1e30f, 1e-30f, real(0x00000001)); t.set(2, 1e30f, 1e30f, 1e-30f, 1); t.op(mul(XYZW, 3, 1, 2)).go();
      check(bits(t.vf[3][0]) == 0x7F7FFFFF && bits(t.vf[3][1]) == 0xFF7FFFFF && !bits(t.vf[3][2]) && !bits(t.vf[3][3]),
      "overflow gives the largest number, underflow and denormals 0");
      check(t.mac == (0xC000 | 0x0200 | 0x0040 | 0x0003) && (t.status & 0x3CF) == 0x3CF, "MAC and status flags of that"); }
    { NEW; t.set(1, 1, 2, 3, 0); t.set(2, 5, 7, 11, 0); t.op(up2(0x2E, XYZ, 1, 2)).op(up(0x2E, XYZ, 3, 2, 1)).go();
      check(t.is(3, 1, 4, -3, 0), "OPMULA and OPMSUB: the outer product"); }
    { NEW; t.set(1, 1, 2, 3, 4); t.set(2, 10, 20, 30, 40); t.i = 3; t.q = 2;
      t.op(up2(0x18 + 1, XYZW, 1, 2)).op(up2(0x08 + 3, XYZW, 2, 0)).op(up(0x0C + 0, XYZW, 3, 1, 2)).op(up2(0x1E, XYZW, 1, 0)).op(up(0x25, XYZW, 4, 1, 0)).go();
      check(t.is(3, 20, 40, 60, 80) && t.is(4, 1, 2, 3, 4), "MULAy, MADDAw, MSUBx, MULAi, MSUBq: the accumulator is ready at once"); }
    { NEW; t.set(1, -1, -5, real(0x7F800001), -0.0f); t.set(2, -2, 3, 1, 0); t.op(up(0x2B, XYZW, 3, 1, 2)).op(up(0x2F, XYZW, 4, 1, 2)).go();
      check(t.vf[3][0] == -1 && t.vf[3][1] == 3 && bits(t.vf[3][2]) == 0x7F800001 && !bits(t.vf[3][3]) && t.vf[4][0] == -2 && t.vf[4][1] == -5 &&
      t.vf[4][2] == 1 && bits(t.vf[4][3]) == 0x80000000 && !t.mac,
            "MAX and MINI on the bit patterns, without flags"); }
    { NEW; t.set(1, 1.99f, -1.99f, 1e20f, -1e20f); t.op(up2(0x14, XYZW, 1, 2)).op(up2(0x15, XYZW, 1, 3)).go();
      check(bits(t.vf[2][0]) == 1 && bits(t.vf[2][1]) == ~0u && bits(t.vf[2][2]) == 0x7FFFFFFF && bits(t.vf[2][3]) == 0x80000000 && bits(t.vf[3][0]) == 31 && int(bits(t.vf[3][1])) == -31, "FTOI0 and FTOI4"); }
    { NEW; t.set(1, real(4096), real(U(-2048)), real(0x7FFFFFFF), 0); t.op(up2(0x12, XYZW, 1, 2)).op(up2(0x10, XYZW, 1, 3)).op(up2(0x13, XYZW, 1, 4)).go();
      check(t.vf[2][0] == 1 && t.vf[2][1] == -0.5f && bits(t.vf[3][2]) == 0x4EFFFFFF && t.vf[4][0] == 0.125f, "ITOF12, ITOF0 (cut off), ITOF15"); }
}

static void flags()
{
    { NEW; t.set(1, -1, 1, 0, 2); t.vi[1] = 0xFF; t.op(sub(XYZW, 0, 1, 0)).nops(2).op(NOP, fmand(2, 1)).op(NOP, fmand(3, 1)).go();
      check(t.vi[2] == 0 && t.vi[3] == 0x82, "FMAND sees the flags after four cycles, not after three"); }
    { NEW; t.set(1, 0, 1, 0, 2); t.op(up2(0x2C, X, 1, 0)).op(up2(0x2C, Y, 1, 0)).nops(2).op(NOP, fsand(2, 0xFFF)).op(NOP, fsand(3, 0xFFF)).go();
      check(t.vi[2] == 0x41 && t.vi[3] == 0x40, "FSAND: the flags of the last one, and those that stay"); }
    { NEW; t.set(1, 3, -3, 1, 0); t.set(2, 0, 0, 0, 2); t.set(3, -3, 0, 0, 0);
      t.op(clip(1, 2)).op(clip(3, 2)).op(NOP).op(NOP, fcand(0xFFFFFF)).op(NOP, iaddi(2, 1, 0)).op(NOP, fcand(0x2)).go();
      check(t.vi[2] == 0 && t.vi[1] == 1 && t.clip == (0x9 << 6 | 0x2), "CLIP: bits, history, and four cycles"); }
    { NEW; t.set(1, 3, 0, 0, 0); t.set(2, 0, 0, 0, -2); t.op(clip(1, 2)).nops(3).op(NOP, fcand(1)).op(NOP, 0x11u << 25 | 0x123456).nops(3).op(NOP, 0x10u << 25 | 0x123456).go();
      check(t.vi[1] == 1 && t.clip == 0x123456, "CLIP takes w without its sign; FCSET, FCEQ"); }
    { NEW; t.set(1, 1, 0, 0, 0); t.op(add(X, 2, 1, 1)).op(sub(X, 0, 2, 2)).nops(2).op(NOP, fsand(2, 1)).op(NOP, fsand(3, 1)).go();
      check(t.vi[2] == 0 && t.vi[3] == 1, "the four cycles count from when the instruction could start"); }
}

static void division()
{
    { NEW; t.q = 5; t.set(1, 1, 3, 0, 0); t.op(NOP, div(1, 0, 1, 1)).nops(5).op(up(0x20, X, 2, 0, 0)).op(up(0x20, Y, 2, 0, 0)).go();
      check(t.vf[2][0] == 5 && bits(t.vf[2][1]) == 0x3EAAAAAB, "DIV: the old Q for six more instructions, then the new one, rounded to nearest"); }
    { NEW; t.q = 5; t.set(1, 1, 4, 0, 0); t.op(NOP, div(1, 0, 1, 1)).op(up(0x20, X, 2, 0, 0), WAITQ).go();
      check(t.vf[2][0] == 0.25f && t.cycles == 11, "WAITQ: the upper half beside it has the new Q"); }
    { NEW; t.q = 5; t.set(1, 1, 4, 16, 0); t.op(NOP, rsqrt(0, 3, 1, 1)).nops(11).op(up(0x20, X, 2, 0, 0)).op(up(0x20, Y, 2, 0, 0), rsqrt(0, 3, 1, 2)).op(up(0x20, Z, 2, 0, 0)).go();
      check(t.is(2, 5, 0.5f, 0.5f, 0) && t.q == 0.25f, "RSQRT takes 13 cycles"); }
    { NEW; t.set(1, 1, 2, 4, 0); t.op(NOP, div(1, 0, 1, 1)).op(up(0x20, X, 2, 0, 0), div(1, 0, 1, 2)).go();
      check(t.vf[2][0] == 0.5f && t.q == 0.25f, "a second DIV waits for the first"); }
    { NEW; t.set(1, -1, 0, 0, 0); t.op(NOP, div(1, 0, 0, 0)).nops(5).op(NOP, fsand(2, 0xFFF)).op(NOP, fsand(3, 0xFFF)).go();
      check(bits(t.q) == 0xFF7FFFFF && t.vi[2] == 0 && t.vi[3] == 0x820, "DIV by 0"); }
    { NEW; t.set(1, -4, 0, 0, 0); t.op(NOP, low2(0x39, 0, 1, 0)).go(); check(t.q == 2 && t.status == 0x410, "SQRT of a negative number"); }
    { NEW; t.p = 9; t.set(1, 3, 4, 0, 0); t.op(NOP, low2(0x72, XYZ, 0, 1)).op(NOP, low2(0x64, X, 2, 0)).op(NOP, WAITP).op(NOP, low2(0x64, Y, 2, 0)).go();
      check(t.is(2, 9, 5, 0, 0), "ELENG, MFP and WAITP"); }
    { NEW; t.set(1, 0.5f, 0.75f, 0.3f, 0); t.op(NOP, low2(0x7C, 0, 0, 1)).op(NOP, WAITP).op(NOP, low2(0x64, X, 2, 0)).op(NOP, low2(0x7D, 1, 0, 1)).op(NOP, WAITP)
      .op(NOP, low2(0x64, Y, 2, 0))
      .op(NOP, low2(0x7E, 2, 0, 1)).op(NOP, WAITP).op(NOP, low2(0x64, Z, 2, 0)).go();
      check(fabs(t.vf[2][0] - sin(0.5)) < 1e-6 && fabs(t.vf[2][1] - atan(0.75)) < 1e-6 && fabs(t.vf[2][2] - exp(-0.3)) < 1e-6, "ESIN, EATAN, EEXP"); }
}

static void branches()
{
    { NEW; t.op(NOP, b(2)).op(NOP, iaddiu(1, 0, 1)).op(NOP, iaddiu(2, 0, 1)).op(NOP, iaddiu(3, 0, 1)).go();
      check(t.vi[1] == 1 && t.vi[2] == 0 && t.vi[3] == 1, "the instruction behind a branch is carried out"); }
    { NEW; t.vi[1] = 1; t.op(NOP, iaddiu(1, 0, 0)).op(NOP, ibne(1, 0, 2)).op(NOP).op(NOP, iaddiu(2, 0, 1)).go();
      check(t.vi[2] == 0 && t.vi[1] == 0, "a branch straight behind an integer result sees the old value"); }
    { NEW; t.vi[1] = 1; t.op(NOP, iaddiu(1, 0, 0)).op(NOP).op(NOP, ibne(1, 0, 2)).op(NOP).op(NOP, iaddiu(2, 0, 1)).go();
      check(t.vi[2] == 1, "with one instruction in between the new one"); }
    { NEW; t.vi[1] = 1; t.set(1, 1, 0, 0, 0); t.op(add(X, 2, 1, 1), iaddiu(1, 0, 0)).op(add(X, 3, 2, 2), ibne(1, 0, 2)).op(NOP).op(NOP, iaddiu(2, 0, 1)).go();
      check(t.vi[2] == 1, "and also when the branch had to wait"); }
    { NEW; t.vi[1] = 0; t.op(NOP, iaddiu(1, 0, 7)).op(NOP, iaddi(1, 1, 1)).op(NOP, ibne(1, 0, 2)).op(NOP).op(NOP, iaddiu(2, 0, 1)).go();
      check(t.vi[2] == 1, "behind two results in a row: the value before both"); }
    { NEW; t.clip = 1; t.op(NOP, fcand(1)).op(NOP, ibne(1, 0, 2)).op(NOP).op(NOP, iaddiu(2, 0, 1)).go(); check(t.vi[2] == 0, "behind FCAND the new one"); }
    { NEW; t.mem(3, 1) = real(0x12345); t.op(NOP, low(4, Y, 1, 0, 3)).op(NOP, ibne(1, 0, 2)).op(NOP).op(NOP, iaddiu(2, 0, 1)).go();
      check(t.vi[1] == 0x2345 && t.vi[2] == 0 && t.cycles == 8, "ILW: the branch waits for it"); }
    { NEW; t.op(NOP, low(0x21, 0, 5, 0, 5)).op(NOP).op(NOP, iaddiu(1, 0, 1)).op(NOP | E).op(NOP).at(6).op(NOP, low(0x24, 0, 0, 5, 0)).op(NOP); t.run(0);
      check(t.vi[5] == 2 && t.vi[1] == 1 && t.pc == 5, "BAL and JR"); }
    { NEW; t.op(NOP | E, iaddiu(1, 0, 1)).op(NOP, iaddiu(2, 0, 1)).op(NOP, iaddiu(3, 0, 1)); t.go(0);
      const bool first = t.vi[1] == 1 && t.vi[2] == 1 && t.vi[3] == 0 && t.pc == 2; t.run(-1);
      check(first && t.vi[3] == 1, "the E bit: one more instruction; then on from there"); }
    { NEW; t.op(NOP | E).op(NOP, b(8)).op(NOP, iaddiu(1, 0, 1)).at(10).op(NOP, iaddiu(2, 0, 1)).go(0); const bool first = t.vi[1] == 0 && t.vi[2] == 0 && t.pc == 10; t.run(-1);
      check(first && t.vi[2] == 1 && t.vi[1] == 0, "a branch behind the E bit: the next run goes on at its target"); }
    { NEW; t.vi[1] = 5; t.op(NOP | E).op(NOP, iaddiu(1, 0, 0)).op(NOP, ibne(1, 0, 2)).op(NOP).op(NOP, iaddiu(2, 0, 1)).go(0); t.run(-1);
      check(t.vi[2] == 1, "a new run finds every result in its register"); }
    { NEW; t.op(NOP, b(-1)).op(NOP); t.run(0); check(!t.error.empty(), "a program without an end is stopped"); }
    { NEW; t.op(NOP, low(0x30, 0, 0, 0, 0)); t.run(0); const std::string first = t.error; t.at(0).op(0x33C); t.run(0);
      check(!first.empty() && !t.error.empty() && t.error != first, "instructions that do not exist are reported"); printf("      (%s; %s)\n", first.c_str(), t.error.c_str()); }
}

static void memory()
{
    { NEW; t.mem(1023, 0) = 1; t.mem(0, 0) = 2; t.vi[1] = 1023; t.op(NOP, low2(0x34, XYZW, 1, 1)).op(NOP, low2(0x34, XYZW, 2, 1)).go();
      check(t.vf[1][0] == 1 && t.vf[2][0] == 2 && t.vi[1] == 1025, "LQI; addresses go round at 1024"); }
    { NEW; t.set(1, 1, 2, 3, 4); t.vi[2] = 0; t.op(NOP, low2(0x37, X | W, 2, 1)).op(NOP, low2(0x35, Y, 2, 1)).go();
      check(t.mem(1023, 0) == 1 && t.mem(1023, 1) == 2 && t.mem(1023, 2) == 0 && t.mem(1023, 3) == 4 && t.vi[2] == 0, "SQD and SQI"); }
    { NEW; t.mem(6, 2) = 8; t.vi[1] = 7; t.op(NOP, low2(0x36, Z, 3, 1)).op(NOP, low(0, Z, 4, 1, 0)).op(NOP, low(0, Z, 5, 1, -6)).go();
      check(t.vf[3][2] == 8 && t.vi[1] == 6 && t.vf[4][2] == 8 && t.vf[5][2] == 0, "LQD, LQ"); }
    { NEW; t.vi[1] = 0xFFFF; t.vi[2] = 9; t.mem(9, 1) = 1; t.op(NOP, low(5, X | Z, 1, 2, 0)).op(NOP, low2(0x3F, W, 1, 2)).op(NOP, low2(0x3E, Z, 3, 2)).go();
      check(t.word(9, 0) == 0xFFFF && t.mem(9, 1) == 1 && t.word(9, 2) == 0xFFFF && t.word(9, 3) == 0xFFFF && t.vi[3] == 0xFFFF, "ISW, ISWR, ILWR"); }
    { NEW; t.top = 0x155; t.itop = 0x2AA; uint32_t where = 0; int kicks = 0; t.kick = [&](uint32_t a) { where = a; kicks++; }; t.vi[4] = 0xFC05;
      t.op(NOP, low2(0x68, 0, 1, 0)).op(NOP, low2(0x69, 0, 2, 0)).op(NOP, low2(0x6C, 0, 0, 4)).go();
      check(t.vi[1] == 0x155 && t.vi[2] == 0x2AA && where == 5 && kicks == 1, "XTOP, XITOP, XGKICK"); }
    { NEW; t.set(1, 1.5f, 0, 0, 0); t.op(NOP, low2(0x42, 0, 0, 1)).op(NOP, low2(0x41, X, 2, 0)).op(NOP, low2(0x40, X, 3, 0)).go();
      check(t.vf[2][0] == 1.5f && bits(t.vf[3][0]) == 0x3F800001, "RINIT, RGET, RNEXT"); }
    { NEW; t.vi[1] = 3; t.vi[2] = 5; t.op(NOP, 0x80000031 | 2 << 16 | 1 << 11 | 3 << 6).op(NOP, iaddi(4, 1, -16)).op(NOP, iaddiu(5, 0, 0x7FFF)).op(NOP, iaddiu(5, 5, 1)).go();
      check(t.vi[3] == 0xFFFE && t.vi[4] == 0xFFF3 && t.vi[5] == 0x8000, "ISUB, IADDI, IADDIU"); }
}

static void game(const char *file)
{
    FILE *fp = fopen(file, "rb");
    if (!fp) { printf("      (%s is not here: the game's programs are not tested)\n", file); return; }
    static uint8_t elf[16 << 20];
    const size_t size = fread(elf, 1, sizeof elf, fp);
    fclose(fp);
    auto word = [&](size_t a) { uint32_t w = 0; if (a + 4 <= size) memcpy(&w, elf + a, 4); return w; };
    size_t at = 0;
    for (uint32_t i = 0, ph = word(28); i < (word(44) & 0xFFFF); i++, ph += 32) if (word(ph) == 1 && 0x31B79C - word(ph + 8) < word(ph + 16)) at = word(ph + 4) + 0x31B79C - word(ph + 8);
    std::unique_ptr<T> program(new T), one(new T);
    int count = 0, blocks = 0;
    for (; blocks < 8; at += 4) {                                               // between the blocks only zeros
        const uint32_t w = word(at), n = w >> 16 & 255 ? w >> 16 & 255 : 256, to = w & 0xFFFF;
        if (!w) continue;
        if (w >> 24 != 0x4A || to + n > 2048 || at + 4 + n * 8 > size) break;
        memcpy(program->code + to * 8, elf + at + 4, n * 8);
        at += n * 8; count += int(n); blocks++;
    }
    check(blocks == 8 && count == 0x74C, "the game's programs: eight blocks, 0x74C instructions");
    int unknown = 0;
    for (int i = 0; i < count; i++) {                                           // each alone, everything else ends at once
        for (int k = 0; k < 2048; k++) one->at(k).op(NOP | E);
        memcpy(one->code + i * 8, program->code + i * 8, 8);
        one->run(i);
        if (!one->error.empty()) { unknown++; printf("      %s\n", one->error.c_str()); }
    }
    check(!unknown, "every instruction of them is known");

    T &t = *program;
    memset(t.data, 0xAA, sizeof t.data);
    t.run(0);                                                                   // clears the memory
    bool clear = true;
    for (int q = 0; q < 1023; q++) for (int f = 0; f < 4; f++) clear &= !t.word(q, f);
    check(t.error.empty() && clear && t.vi[1] == 0x400, "program 0x00 clears the memory");
    memset(t.data, 0xAA, sizeof t.data);
    for (int q = 0; q < 6; q++) for (int f = 0; f < 4; f++) t.mem(0x20 + q, f) = float(q * 4 + f);
    t.itop = 0x20;
    t.run(0x2E);                                                                // one matrix for all 64 bones
    bool same = true;
    for (int q = 0; q < 256; q++) for (int f = 0; f < 4; f++) same &= t.mem(0x100 + q, f) == float((q & 3) * 4 + f);
    check(t.error.empty() && same && t.word(0xFF, 0) == 0xAAAAAAAA && t.word(0x200, 0) == 0xAAAAAAAA, "program 0x2E fills exactly the 64 matrices from 0x100 on");

    // The three programs that the game copies to the end of the micro memory when it needs them (loadProgram in mapdraw.cpp and floordraw.cpp): they end at 0x7FF.
    static const uint32_t extra[3][2] = { { 0x333DF0, 0x334120 }, { 0x334120, 0x334450 }, { 0x334450, 0x334760 } };
    int wrong = 0;
    for (const uint32_t (&e)[2] : extra) {
        size_t from = 0;
        for (uint32_t i = 0, ph = word(28); i < (word(44) & 0xFFFF); i++, ph += 32) if (word(ph) == 1 && e[0] - word(ph + 8) < word(ph + 16)) from = word(ph + 4) + e[0] - word(ph + 8);
        const uint32_t bytes = e[1] - e[0], first = (0x4000 - ((bytes + 15) & ~15u)) / 8;
        if (!from || from + bytes > size) { wrong++; continue; }
        for (uint32_t i = first; i < first + bytes / 8; i++) {
            for (int k = 0; k < 2048; k++) one->at(k).op(NOP | E);
            memcpy(one->code + i * 8, elf + from + (i - first) * 8, 8);
            one->run(int(i));
            if (!one->error.empty()) { wrong++; printf("      %s\n", one->error.c_str()); }
        }
    }
    check(!wrong, "nor is one unknown in the programs for the floor, the map and the swoosh");

    {   // 0x02 loadMatrix: the matrix to vf1..vf4, and 256 / the length of each of its rows x, y, z to quadword 1022. RSQRT, WAITQ, and constants one pair ahead
        T &t = *program;
        t.top = 0x30; t.itop = 7;
        for (int q = 0; q < 4; q++) for (int f = 0; f < 4; f++) t.mem(0x30 + q, f) = q == f ? float(2 << q) : 0;
        t.run(2);
        check(t.error.empty() && t.vf[3][2] == 8 && t.mem(1022, 0) == 128 && t.mem(1022, 1) == 64 && t.mem(1022, 2) == 32 && t.word(1022, 3) == 7, "program 0x02: matrix and scale");
    }
    // 0x16 and 0x46, the world without lights: positions times matrix, divided by w, moved to the middle of the GS's plane, sent to the places the indices name. The loop works on three vertices
    // at a time and is planned to the cycle (Q exactly seven after the DIV), and the clip loop behind it counts on FCAND seeing four cycles back. One vertex is outside.
    for (int buffer = 0; buffer < 2; buffer++) {
        T &t = *program;
        // At `in`: the positions (count + 2 of them are read), at in + 2 * count the indices, behind them a line with the number of vertices to copy (none), then the GIF tag
        const int in = buffer ? 0x27B : 0x100, out = buffer ? 0x181 : 0x2FC, count = 6, outside = 2;
        memset(t.data, 0, sizeof t.data);
        t.top = 0x20; t.itop = 1;                                               // clip
        t.mem(0x20, 0) = 2; t.mem(0x21, 1) = 4; t.mem(0x22, 2) = 0x1p42f; t.mem(0x23, 0) = 6; t.mem(0x23, 3) = 2;
        t.run(0x16);
        for (int f = 0; f < 4; f++) t.vf[5][f] = 0;                             // no light
        auto integer = [&](int q, int f, int v) { memcpy(t.data + q * 16 + f * 4, &v, 4); };
        for (int k = 0; k < count + 2; k++) {
            const bool real = k < count, bad = k == outside;
            integer(in + k, 0, real ? (bad ? 2000 : k + 1) * 16 : 0); integer(in + k, 1, real ? (k + 2) * 16 : 0); integer(in + k, 2, real ? k * 32 : 0);
            integer(in + 2 * count + k, 0, k >= 2 ? 3 * (k - 2) : 90);          // a vertex is written two rounds after it was read
            integer(in + 2 * count + k, 1, 93); integer(in + 2 * count + k, 2, 96);
        }
        integer(in + 3 * count + 3, 0, 0x8000 | count);                         // the GIF tag: so many vertices
        uint32_t kicked = 0; int kicks = 0;
        t.kick = [&](uint32_t a) { kicked = a; kicks++; };
        t.itop = uint16_t(count); t.top = uint16_t(in);
        t.run(0x46);
        bool places = true, marks = true;
        for (int k = 0; k < count; k++) {
            const float x = float(k == outside ? 2000 : k + 1) + 3, y = 2 * float(k + 2);
            const int at = out + 3 * k + 2;
            places &= t.mem(at, 0) == 526336 + x && t.mem(at, 1) == 526336 + y && t.word(at, 2) == 0x60000000u + uint32_t(k);           // z: 2^65 is added, so that the bits count up
            marks &= (t.word(at, 3) >> 15 & 1) == (k >= outside && k < outside + 3);
        }
        t.kick = nullptr;
        check(t.error.empty() && kicks == 1 && int(kicked) == out - 1 && t.word(out - 1, 0) == uint32_t(0x8000 | count), buffer ? "program 0x46, other buffer: one packet" : "program 0x46: one packet");
        check(places, "    every vertex is where it belongs");
        check(marks, "    the vertex outside marks three triangles, and no others");
        if (!places || !marks) for (int k = 0; k < count; k++) printf("      %d: %g %g %08X %08X\n", k, t.mem(out + 3 * k + 2, 0), t.mem(out + 3 * k + 2, 1), t.word(out + 3 * k + 2, 2), t.word(out + 3 * k + 2, 3));
    }
}

int main(int argc, char **argv)
{
    registers(); arithmetic(); flags(); division(); branches(); memory();
    game(argc > 1 ? argv[1] : "iso/SLUS_205.65");
    printf("\n%s: %d passed, %d failed\n", failed ? "FAILED" : "ALL PASSED", passed, failed);
    return failed != 0;
}
