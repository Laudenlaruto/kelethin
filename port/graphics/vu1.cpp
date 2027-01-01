// The vector unit 1 of the reference renderer: carries out the game's own programs (eight MPG blocks from 0x31B79C on), one pair of instructions after the other, with the cycles counted.
//
// The cycles matter: flags, Q and P change a fixed time after the instruction that makes them, and the programs are written for that. So everything that arrives late is an Event with the cycle
// from which on it can be seen, and an instruction whose registers are not ready yet waits. Registers themselves are written at once, since nobody can read them before the wait is over.
//
// Sums are exact and then cut off, as in port/ee. The chip's adder is said to drop the bits of the smaller number that lie more than one place below the larger one's last BEFORE it adds, which
// can differ by one in the last place when the signs differ (a sixteenth of a pixel once 526336 has been added).
//
// Not here: the wait of an XGKICK for the one before (the packet is handed over at once and whole), and the D and T bits (stops for a debugger).
#include "port/graphics/ps2draw.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace ps2 {
namespace {

inline uint32_t bits(float v) { uint32_t b; memcpy(&b, &v, 4); return b; }
inline void put(float &to, uint32_t b) { memcpy(&to, &b, 4); }          // never through a float register: integers pass through here, too

// ---- floats. Numbers go in as doubles, where the product of two is exact and a sum nearly so, and come out cut off to a float. So the rounding mode of the machine plays no part.
const uint32_t LARGEST = 0x7F7FFFFF;
inline double value(uint32_t b)             // for arithmetic: no denormals, and what would be infinity or NaN is the largest number (as in port/ee/ee.cpp)
{
    if (!(b & 0x7F800000)) b &= 0x80000000;
    else if ((b & 0x7F800000) == 0x7F800000) b = (b & 0x80000000) | LARGEST;
    float v; memcpy(&v, &b, 4);
    return v;
}
enum { ZERO = 1, SIGN = 0x10, UNDER = 0x100, OVER = 0x1000 };           // the flags of one field, at the place of w in the MAC register
inline uint32_t cut(double v, uint32_t *flags = nullptr)
{
    uint64_t d; memcpy(&d, &v, 8);
    const uint32_t sign = uint32_t(d >> 32) & 0x80000000;
    const int e = int(d >> 52 & 0x7FF) - 1023 + 127;
    uint32_t f = sign ? SIGN : 0, b;
    if (!(d << 1)) b = sign, f |= ZERO;
    else if (e <= 0) b = sign, f |= ZERO | UNDER;
    else if (e >= 255) b = sign | LARGEST, f |= OVER;
    else b = sign | uint32_t(e) << 23 | uint32_t(d >> 29 & 0x7FFFFF);
    if (flags) *flags = f;
    return b;
}
inline double sum(double a, double b)       // rounded toward zero also where the numbers are too far apart for a double
{
    double s = a + b;
    const double t = s - a, rest = (a - (s - t)) + (b - t);
    if (rest != 0 && s != 0 && (rest < 0) != (s < 0)) { uint64_t d; memcpy(&d, &s, 8); d--; memcpy(&s, &d, 8); }
    return s;
}
inline uint32_t nearest(double v)            // division and square root: rounded to the nearest number, whatever the machine is set to
{
    uint64_t d; memcpy(&d, &v, 8);
    if (d << 1) d += 0x0FFFFFFF + (d >> 29 & 1);
    memcpy(&v, &d, 8);
    return cut(v);
}
inline uint32_t larger(uint32_t a, uint32_t b, bool max)                // on the bit patterns: sign and size
{
    const int32_t x = int32_t(a), y = int32_t(b);
    const bool first = x < 0 && y < 0 ? x < y : x > y;                  // a is the larger one
    return first == max ? a : b;
}
inline uint32_t toInt(uint32_t b, int shift)
{
    const int e = int(b >> 23 & 255) - 127 + shift;
    if (e < 0) return 0;
    if (e >= 31) return b >> 31 ? 0x80000000 : 0x7FFFFFFF;
    const uint64_t n = uint64_t((b & 0x7FFFFF) | 0x800000) << e >> 23;
    return b >> 31 ? uint32_t(-int64_t(n)) : uint32_t(n);
}

// ---- which registers an instruction reads. Fields as in the instruction word: 8 is x, 1 is w
struct Reads { int a = 0, b = 0; uint32_t fa = 0, fb = 0, vi = 0; };
inline uint32_t field(uint32_t n) { return 8u >> (n & 3); }
inline int index2(uint32_t op) { return int((op & 3) | (op >> 4 & 0x7C)); }             // the long opcode of the "special" instructions, upper and lower

Reads upperReads(uint32_t op)
{
    Reads r;
    const uint32_t to = op >> 21 & 15;
    const bool second = (op & 63) >= 0x3C;
    const int k = second ? index2(op) : int(op & 63);
    if (second && k >= 0x2F) return r;                                  // nop
    r.a = op >> 11 & 31; r.fa = to;
    const int ft = op >> 16 & 31;
    if (second && k == 0x1F) r.fa = 14, r.b = ft, r.fb = 1;             // clip
    else if (second && ((k >= 0x10 && k < 0x18) || k == 0x1D)) return r;                // itof, ftoi, abs
    else if (k < 0x1C) r.b = ft, r.fb = field(k);
    else if (k == 0x2E) r.fa = r.fb = 14, r.b = ft;                     // the outer product
    else if (k >= 0x28) r.b = ft, r.fb = to;
    return r;
}
Reads lowerReads(uint32_t op)
{
    Reads r;
    const uint32_t to = op >> 21 & 15, it = 1u << (op >> 16 & 15), is = 1u << (op >> 11 & 15);
    const int fs = op >> 11 & 31, ft = op >> 16 & 31, o = op >> 25;
    if (o != 0x40) {
        if (o == 1) r.a = fs, r.fa = to, r.vi = it;
        else if (o == 5 || o == 0x28 || o == 0x29) r.vi = it | is;
        else if (o == 0 || o == 4 || o == 8 || o == 9 || o == 0x18 || o == 0x1A || o == 0x1B || o == 0x24 || o == 0x25 || o >= 0x2C) r.vi = is;
        return r;
    }
    if ((op & 63) < 0x3C) { r.vi = (op & 63) == 0x32 ? is : it | is; return r; }
    const int k = index2(op);
    if (k == 0x30) r.a = fs, r.fa = to;
    else if (k == 0x31) r.a = fs, r.fa = (to >> 1) | (to << 3 & 8);
    else if (k == 0x35 || k == 0x37) r.a = fs, r.fa = to, r.vi = it;
    else if (k == 0x34 || k == 0x36 || k == 0x3D || k == 0x3E || k == 0x6C) r.vi = is;
    else if (k == 0x3F) r.vi = it | is;
    else if (k >= 0x38 && k <= 0x3A) { r.b = ft; r.fb = field(op >> 23); if (k != 0x39) r.a = fs, r.fa = field(op >> 21); }
    else if (k == 0x3C || k == 0x42 || k == 0x43 || (k >= 0x78 && k != 0x7B)) r.a = fs, r.fa = field(op >> 21);
    else if (k >= 0x70 && k <= 0x76) r.a = fs, r.fa = k == 0x74 ? 12 : k == 0x75 ? 10 : k == 0x76 ? 15 : 14;
    return r;
}

struct Event {
    uint64_t time;
    enum Kind { FMAC, CLIP, SETSTATUS, SETCLIP, DIVISION, EFU } kind;   // of two at the same time the later one here wins: FSSET and FCSET over the upper half
    uint32_t value, flags;
};

// What is the same every time a pair is carried out; kept until other code lies there.
struct Known {
    uint64_t word = ~0ull;
    int fields[16] = {}, count = 0;                                     // the vector registers read, one entry for every field: register * 4 + field
    int ints[4] = {}, intCount = 0;
    bool constant = false, divides = false, elementary = false;
    void look(uint64_t w)
    {
        word = w, count = intCount = 0;
        const uint32_t low = uint32_t(w), up = uint32_t(w >> 32);
        constant = up >> 31, divides = elementary = false;
        auto add = [&](const Reads &r) {
            for (int i = 0; i < 4; i++) {
                if (r.fa & field(uint32_t(i))) fields[count++] = r.a * 4 + i;
                if (r.fb & field(uint32_t(i))) fields[count++] = r.b * 4 + i;
            }
            for (int i = 1; i < 16; i++) if (r.vi >> i & 1) ints[intCount++] = i;
        };
        add(upperReads(up));
        if (constant) return;
        add(lowerReads(low));
        if (low >> 25 == 0x40 && (low & 63) >= 0x3C) {
            const int k = index2(low);
            divides = k >= 0x38 && k <= 0x3B, elementary = k >= 0x70;
        }
    }
};

// One run of a program. The unit is empty when a run begins: the VIF waits for the end of the one before.
struct Run {
    Vu1 &v;
    uint64_t now;
    uint64_t ready[32][4] = {}, readyInt[16] = {};                      // the first cycle in which a register can be read
    uint64_t divider = 0, efu = 0;                                      // when Q and P are done
    std::vector<Event> events;                                          // but for the flags of the upper half, which come in their order:
    Event sums[8];
    uint32_t sumFirst = 0, sumCount = 0;
    struct Late { uint64_t time = 0; uint16_t before = 0; bool late = false; } history[16][4];         // the last writes to every integer register, the newest first
    uint32_t next = 0;                                                  // the instruction behind this one; a branch changes the one after that
    uint32_t after = 0;
    int target = 0;                                                     // the lower half's result for a vector register, written after the upper half has read
    uint32_t targetFields = 0, result[4] = {};

    explicit Run(Vu1 &u) : v(u), now(u.cycles) {}

    void stop(const char *what, uint32_t op)
    {
        char text[120];
        snprintf(text, sizeof text, "VU1 at 0x%03X: %s (%08X)", v.pc, what, op);
        if (v.error.empty()) v.error = text;
    }

    // ---- what arrives late
    void happen(const Event &e)
    {
        switch (e.kind) {
        case Event::FMAC: v.mac = e.value; v.status = (v.status & ~0xFu) | e.flags | e.flags << 6; break;
        case Event::CLIP: v.clip = (v.clip << 6 | e.value) & 0xFFFFFF; break;
        case Event::SETSTATUS: v.status = (v.status & 0x3F) | (e.value & 0xFC0); break;
        case Event::SETCLIP: v.clip = e.value; break;
        case Event::DIVISION: put(v.q, e.value); v.status = (v.status & ~0x30u) | e.flags | e.flags << 6; break;
        case Event::EFU: put(v.p, e.value); break;
        }
    }
    void arrive(uint64_t until)
    {
        if (events.empty()) {
            while (sumCount && sums[sumFirst].time <= until) happen(sums[sumFirst]), sumFirst = (sumFirst + 1) & 7, sumCount--;
            return;
        }
        for (;;) {
            size_t first = events.size();
            for (size_t i = 0; i < events.size(); i++) {
                if (events[i].time > until) continue;
                if (first == events.size() || events[i].time < events[first].time || (events[i].time == events[first].time && events[i].kind < events[first].kind)) first = i;
            }
            if (sumCount && sums[sumFirst].time <= until && (first == events.size() || sums[sumFirst].time <= events[first].time)) {
                happen(sums[sumFirst]), sumFirst = (sumFirst + 1) & 7, sumCount--;
                continue;
            }
            if (first == events.size()) return;
            happen(events[first]);
            events.erase(events.begin() + long(first));
        }
    }

    // ---- integer registers
    void setInt(uint32_t n, uint32_t value, bool late, int cycles = 1)
    {
        n &= 15;
        if (!n) return;
        for (int i = 3; i; i--) history[n][i] = history[n][i - 1];
        history[n][0].time = now; history[n][0].before = v.vi[n]; history[n][0].late = late;
        v.vi[n] = uint16_t(value);
        readyInt[n] = now + uint64_t(cycles);
    }
    // What a branch sees. A result of the integer unit takes four more cycles to its register, and a branch straight behind it reads the register itself, not the result on its way. So it sees
    // the value from before ALL the writes of the last four cycles, not only the last one: the loops at 0x117 and 0x25E of the game (four SQI with vi2++, the IBNE before the fourth, the end
    // given as start + 0xFB) end after their 64 matrices only this way; with the value of one write before they would never end. With another instruction in between the new value is there
    // (0x4F: SQI, NOP, IBNE, and the end is given exactly). Flag instructions (0xC7: FCAND, IBNE) give the new value.
    // XTOP and XITOP are taken to do so, too; that is not proven. The only place where it matters is 0x254, and the word it sets (1016.x) is read by none of the game's programs.
    uint16_t branchInt(uint32_t n)
    {
        n &= 15;
        uint16_t seen = v.vi[n];
        const Late *h = history[n];
        if (!h[0].late || h[0].time + 1 != now) return seen;
        for (int i = 0; i < 4 && h[i].late && h[i].time + 4 >= now; i++) seen = h[i].before;
        return seen;
    }

    // ---- memory
    uint8_t *memory(uint32_t address) { return v.data + (address & 1023) * 16; }
    void load(uint32_t ft, uint32_t to, uint32_t address) { memcpy(result, memory(address), 16); target = int(ft); targetFields = to; }
    void store(uint32_t fs, uint32_t to, uint32_t address)
    {
        for (int i = 0; i < 4; i++) if (to & field(i)) memcpy(memory(address) + 4 * i, &v.vf[fs][i], 4);
    }
    void loadInt(uint32_t it, uint32_t to, uint32_t address)
    {
        uint16_t n = 0;
        for (int i = 3; i >= 0; i--) if (to & field(i)) memcpy(&n, memory(address) + 4 * i, 2);
        setInt(it, n, false, 4);
    }
    void storeInt(uint32_t it, uint32_t to, uint32_t address)
    {
        const uint32_t n = v.vi[it & 15];
        for (int i = 0; i < 4; i++) if (to & field(i)) memcpy(memory(address) + 4 * i, &n, 4);
    }

    // ---- the units of their own: division and the elementary functions
    void divide(int k, uint32_t a, uint32_t b)
    {
        const uint32_t sign = (a ^ (k == 0x38 ? b : 0)) & 0x80000000;
        const double x = value(a), y = value(b);
        uint32_t flags = 0, r;
        if (k == 0x39) { if (y < 0) flags = 0x10; r = nearest(sqrt(fabs(y))); }                                         // sqrt; I: of a negative number
        else {
            if (k == 0x3A && y < 0) flags = 0x10;
            if (y == 0) { flags |= x == 0 ? 0x10 : 0x20; r = k == 0x3A && x == 0 ? sign : sign | LARGEST; }             // I: 0/0, D: anything else by 0
            else r = nearest(x / (k == 0x38 ? y : value(nearest(sqrt(fabs(y))))));
        }
        divider = now + (k == 0x3A ? 13 : 7);
        events.push_back({ divider, Event::DIVISION, r, flags });
    }
    static double atan0(double t)           // the unit's own series; t = (x - 1) / (x + 1)
    {
        static const double c[8] = { 0.999999344348907, -0.333298563957214, 0.199465364217758, -0.130853369832039, 0.096420042216778, -0.055909886956215, 0.021861229091883, -0.004054057877511 };
        double r = 0;
        for (int i = 7; i >= 0; i--) r = r * t * t + c[i];
        return r * t + 0.785398185253143;
    }
    // None of these is in the game's programs. They follow the published series, but calculate in doubles, so the last bits may differ from the hardware.
    void elementary(int k, const float *f, uint32_t fsf)
    {
        const double x = value(bits(f[0])), y = value(bits(f[1])), z = value(bits(f[2])), w = value(bits(f[3])), s = value(bits(f[fsf])), square = x * x + y * y + z * z;
        double r = 0;
        int cycles = 0;
        auto by = [](double a, double b) { return b != 0 ? a / b : std::signbit(a) != std::signbit(b) ? -1e300 : 1e300; };
        switch (k) {
        case 0x70: r = square; cycles = 11; break;                                                                      // esadd
        case 0x71: r = by(1, square); cycles = 18; break;                                                               // ersadd
        case 0x72: r = sqrt(square); cycles = 18; break;                                                                // eleng
        case 0x73: r = by(1, sqrt(square)); cycles = 24; break;                                                         // erleng
        case 0x74: r = atan0(by(y - x, x + y)); cycles = 54; break;                                                     // eatanxy
        case 0x75: r = atan0(by(z - x, x + z)); cycles = 54; break;                                                     // eatanxz
        case 0x76: r = x + y + z + w; cycles = 12; break;                                                               // esum
        case 0x78: r = sqrt(fabs(s)); cycles = 12; break;                                                               // esqrt
        case 0x79: r = by(1, sqrt(fabs(s))); cycles = 18; break;                                                        // ersqrt
        case 0x7A: r = by(1, s); cycles = 12; break;                                                                    // ercpr
        case 0x7C: { const double q = s * s; r = s * (1 + q * (-0.166666567325592 + q * (0.008333025500178 + q * (-0.000198074136279 + q * 0.000002601886990)))); cycles = 29; break; }    // esin
        case 0x7D: r = atan0(by(s - 1, s + 1)); cycles = 54; break;                                                     // eatan
        case 0x7E: r = 1 + s * (0.249998688697815 + s * (0.031257584691048 + s * (0.002591371303424 + s * (0.000171562001924 + s * (0.000005430199963 + s * 0.000000690600018)))));
                   r = by(1, r * r * r * r); cycles = 44; break;                                                        // eexp: e to the power of -s
        }
        efu = now + uint64_t(cycles);
        events.push_back({ efu, Event::EFU, cut(r), 0 });
    }

    // ---- the lower half
    void lower(uint32_t op)
    {
        const uint32_t to = op >> 21 & 15, ft = op >> 16 & 31, fs = op >> 11 & 31, it = ft & 15, is = fs & 15, o = op >> 25;
        const uint32_t near = ((op & 0x7FF) ^ 0x400) - 0x400;                                                           // 11 bits with a sign
        const uint32_t wide = (op & 0x7FF) | (op >> 10 & 0x7800), flags12 = (op & 0x7FF) | (op >> 10 & 0x800), flags24 = op & 0xFFFFFF;
        const uint16_t s = v.vi[is], t = v.vi[it];
        auto branch = [&](bool yes, uint32_t where) { if (yes) after = where & 2047; };
        const uint32_t there = v.pc + 1 + near, link = next + 1;
        switch (o) {
        case 0x00: load(ft, to, s + near); return;                                                                      // lq
        case 0x01: store(fs, to, t + near); return;                                                                     // sq
        case 0x04: loadInt(it, to, s + near); return;                                                                   // ilw
        case 0x05: storeInt(it, to, s + near); return;                                                                  // isw
        case 0x08: setInt(it, s + wide, true); return;                                                                  // iaddiu
        case 0x09: setInt(it, s - wide, true); return;                                                                  // isubiu
        case 0x10: setInt(1, v.clip == flags24, false); return;                                                         // fceq
        case 0x11: events.push_back({ now + 4, Event::SETCLIP, flags24, 0 }); return;                                   // fcset
        case 0x12: setInt(1, (v.clip & flags24) != 0, false); return;                                                   // fcand
        case 0x13: setInt(1, (v.clip | flags24) == 0xFFFFFF, false); return;                                            // fcor
        case 0x14: setInt(it, v.status == flags12, false); return;                                                      // fseq
        case 0x15: events.push_back({ now + 4, Event::SETSTATUS, flags12, 0 }); return;                                 // fsset
        case 0x16: setInt(it, v.status & flags12, false); return;                                                       // fsand
        case 0x17: setInt(it, v.status | flags12, false); return;                                                       // fsor
        case 0x18: setInt(it, v.mac == s, false); return;                                                               // fmeq
        case 0x1A: setInt(it, v.mac & s, false); return;                                                                // fmand
        case 0x1B: setInt(it, v.mac | s, false); return;                                                                // fmor
        case 0x1C: setInt(it, v.clip & 0xFFF, false); return;                                                           // fcget
        case 0x20: branch(true, there); return;                                                                         // b
        case 0x21: branch(true, there); setInt(it, link & 2047, true); return;                                          // bal
        case 0x24: branch(true, s); return;                                                                             // jr
        case 0x25: branch(true, s); setInt(it, link & 2047, true); return;                                              // jalr
        case 0x28: branch(branchInt(it) == branchInt(is), there); return;                                               // ibeq
        case 0x29: branch(branchInt(it) != branchInt(is), there); return;                                               // ibne
        case 0x2C: branch(int16_t(branchInt(is)) < 0, there); return;                                                   // ibltz
        case 0x2D: branch(int16_t(branchInt(is)) > 0, there); return;                                                   // ibgtz
        case 0x2E: branch(int16_t(branchInt(is)) <= 0, there); return;                                                  // iblez
        case 0x2F: branch(int16_t(branchInt(is)) >= 0, there); return;                                                  // ibgez
        case 0x40: break;
        default: stop("lower instruction not known", op); return;
        }
        const uint32_t id = op >> 6 & 15, fsf = op >> 21 & 3, ftf = op >> 23 & 3;
        switch (op & 63) {
        case 0x30: setInt(id, s + t, true); return;                                                                     // iadd
        case 0x31: setInt(id, s - t, true); return;                                                                     // isub
        case 0x32: setInt(it, s + (((op >> 6 & 31) ^ 16) - 16), true); return;                                          // iaddi
        case 0x34: setInt(id, s & t, true); return;                                                                     // iand
        case 0x35: setInt(id, s | t, true); return;                                                                     // ior
        case 0x3C: case 0x3D: case 0x3E: case 0x3F: break;
        default: stop("lower instruction not known", op); return;
        }
        auto fill = [&](uint32_t b) { for (uint32_t &r : result) r = b; target = int(ft); targetFields = to; };
        const int k = index2(op);
        switch (k) {
        case 0x30: memcpy(result, v.vf[fs], 16); target = int(ft); targetFields = to; return;                           // move, and with no fields the nop
        case 0x31: for (int i = 0; i < 4; i++) result[i] = bits(v.vf[fs][(i + 1) & 3]); target = int(ft); targetFields = to; return;                    // mr32
        case 0x34: load(ft, to, s); setInt(is, s + 1u, true); return;                                                   // lqi
        case 0x35: store(fs, to, t); setInt(it, t + 1u, true); return;                                                  // sqi
        case 0x36: setInt(is, s - 1u, true); load(ft, to, v.vi[is]); return;                                            // lqd
        case 0x37: setInt(it, t - 1u, true); store(fs, to, v.vi[it]); return;                                           // sqd
        case 0x38: case 0x39: case 0x3A: divide(k, bits(v.vf[fs][fsf]), bits(v.vf[ft][ftf])); return;                   // div, sqrt, rsqrt
        case 0x3B: return;                                                                                              // waitq: has waited
        case 0x3C: setInt(it, bits(v.vf[fs][fsf]), true); return;                                                       // mtir
        case 0x3D: fill(uint32_t(int32_t(int16_t(s)))); return;                                                         // mfir
        case 0x3E: loadInt(it, to, s); return;                                                                          // ilwr
        case 0x3F: storeInt(it, to, s); return;                                                                         // iswr
        case 0x40: v.r = 0x3F800000 | ((v.r << 1 | ((v.r >> 4 ^ v.r >> 22) & 1)) & 0x7FFFFF); fill(v.r); return;        // rnext
        case 0x41: fill(v.r); return;                                                                                   // rget
        case 0x42: v.r = 0x3F800000 | (bits(v.vf[fs][fsf]) & 0x7FFFFF); return;                                         // rinit
        case 0x43: v.r = 0x3F800000 | ((v.r ^ bits(v.vf[fs][fsf])) & 0x7FFFFF); return;                                 // rxor
        case 0x64: fill(bits(v.p)); return;                                                                             // mfp
        case 0x68: setInt(it, v.top & 1023, false); return;                                                             // xtop
        case 0x69: setInt(it, v.itop & 1023, false); return;                                                            // xitop
        case 0x6C: if (v.kick) v.kick(s & 1023); return;                                                                // xgkick
        case 0x7B: return;                                                                                              // waitp
        }
        if ((k >= 0x70 && k <= 0x76) || (k >= 0x78 && k <= 0x7E)) elementary(k, v.vf[fs], fsf);
        else stop("lower instruction not known", op);
    }

    // ---- the upper half
    void upper(uint32_t op)
    {
        const uint32_t to = op >> 21 & 15, ft = op >> 16 & 31, fs = op >> 11 & 31, fd = op >> 6 & 31;
        const bool second = (op & 63) >= 0x3C;
        const int k = second ? index2(op) : int(op & 63);
        if (second && k == 0x2F) return;                                                                                // nop
        if (second && (k == 0x2B || k > 0x2F)) { stop("upper instruction not known", op); return; }
        uint32_t a[4], b[4], r[4];
        memcpy(a, v.vf[fs], 16); memcpy(b, v.vf[ft], 16);
        auto write = [&](uint32_t n) {
            if (n) for (int i = 0; i < 4; i++) if (to & field(i)) put(v.vf[n][i], r[i]), ready[n][i] = now + 4;
        };
        if (second && k == 0x1F) {                                                                                      // clip: x y z against w, bits +x -x +y -y +z -z
            const uint32_t size = b[3] & 0x7FFFFFFF, w = size < 0x800000 ? 0 : size;
            uint32_t out = 0;
            for (int i = 0; i < 3; i++) if ((a[i] & 0x7FFFFFFF) >= 0x800000 && (a[i] & 0x7FFFFFFF) > w) out |= (a[i] >> 31 ? 2u : 1u) << 2 * i;
            events.push_back({ now + 4, Event::CLIP, out, 0 });
            return;
        }
        if (second && ((k >= 0x10 && k < 0x18) || k == 0x1D)) {                                                         // itof, ftoi, abs: no flags
            static const int shifts[4] = { 0, 4, 12, 15 };
            const int shift = shifts[k & 3];
            for (int i = 0; i < 4; i++) r[i] = k == 0x1D ? a[i] & 0x7FFFFFFF : k < 0x14 ? cut(double(int32_t(a[i])) / (1 << shift)) : toInt(a[i], shift);
            write(ft);
            return;
        }
        // the second operand: one field of ft, Q, I, or all of ft
        if (k < 0x1C) { const uint32_t one = b[k & 3]; for (uint32_t &x : b) x = one; }
        else if (k < 0x28) {
            const bool q = k == 0x1C || k == 0x20 || k == 0x21 || k == 0x24 || k == 0x25;
            for (uint32_t &x : b) x = bits(q ? v.q : v.i);
        }
        if (!second && ((k >= 0x10 && k < 0x18) || k == 0x1D || k == 0x1F || k == 0x2B || k == 0x2F)) {                 // max, mini: no flags
            const bool max = (k >= 0x10 && k < 0x14) || k == 0x1D || k == 0x2B;
            for (int i = 0; i < 4; i++) r[i] = larger(a[i], b[i], max);
            write(fd);
            return;
        }
        enum { ADD, SUB, MADD, MSUB, MUL } what;
        if (k < 0x10) what = k < 4 ? ADD : k < 8 ? SUB : k < 12 ? MADD : MSUB;
        else if (k < 0x1F) what = MUL;
        else if (k < 0x28) what = k & 1 ? (k < 0x24 ? MADD : MSUB) : k < 0x24 ? ADD : SUB;
        else what = k == 0x28 ? ADD : k == 0x29 ? MADD : k == 0x2A ? MUL : k == 0x2C ? SUB : k == 0x2D ? MSUB : second ? MUL : MSUB;
        if (k == 0x2E) {                                                                                                // opmula, opmsub: y*z z*x x*y
            const uint32_t x[4] = { a[1], a[2], a[0], a[3] }, y[4] = { b[2], b[0], b[1], b[3] };
            memcpy(a, x, 16); memcpy(b, y, 16);
        }
        uint32_t mac = 0, status = 0;
        for (int i = 0; i < 4; i++) {
            if (!(to & field(i))) continue;
            double x = value(a[i]), y = value(b[i]);
            if (what >= MADD) x = x * y;
            if (what == MADD || what == MSUB) y = value(cut(x)), x = value(bits(v.acc[i]));                             // the product is cut off before the sum
            if (what == SUB || what == MSUB) y = -y;
            uint32_t flags;
            r[i] = cut(what == MUL ? x : sum(x, y), &flags);
            mac |= flags << (3 - i);
        }
        for (int i = 0; i < 4; i++) if (mac >> 4 * i & 15) status |= 1u << i;
        sums[(sumFirst + sumCount++) & 7] = { now + 4, Event::FMAC, mac, status };          // one in every cycle and four cycles on the way: never more than five
        if (!second) write(fd);
        else for (int i = 0; i < 4; i++) if (to & field(i)) put(v.acc[i], r[i]);                                        // ready for the next instruction
    }

    // ---- a pair
    void pair()
    {
        uint32_t low, up;
        memcpy(&low, v.code + v.pc * 8, 4); memcpy(&up, v.code + v.pc * 8 + 4, 4);
        static thread_local Known all[2048];
        Known &k = all[v.pc];
        if (const uint64_t word = uint64_t(up) << 32 | low; k.word != word) k.look(word);
        const bool constant = k.constant;
        const uint64_t *of = &ready[0][0];
        for (int i = 0; i < k.count; i++) now = std::max(now, of[k.fields[i]]);
        for (int i = 0; i < k.intCount; i++) now = std::max(now, readyInt[k.ints[i]]);
        if (k.divides && divider > now) now = divider;                  // waitq, or the unit is still busy
        if (k.elementary && efu > now) now = efu;
        arrive(now);
        target = 0;
        if (!constant) lower(low);                      // reads before the upper half writes; its own result for a vector register waits in `result`
        upper(up);
        if (target && !(target == upperTarget(up)))     // both halves to the same register: the upper one counts
            for (int i = 0; i < 4; i++) if (targetFields & field(i)) put(v.vf[target][i], result[i]), ready[target][i] = now + 4;
        // The constant is there for the NEXT pair; the upper half beside it still has the old one. The programs are written so: 0x79 ADDI.x [I = 1], 0x7A ADDI.y is (2, 1), with the 2 from 0x78.
        if (constant) put(v.i, low);
        now++;
    }
    static int upperTarget(uint32_t op)
    {
        if ((op & 63) < 0x3C) return op >> 6 & 31;
        const int k = index2(op);
        return (k >= 0x10 && k < 0x18) || k == 0x1D ? op >> 16 & 31 : 0;
    }
};

}  // namespace

void Vu1::run(int start)
{
    static const float zero[4] = { 0, 0, 0, 1 };
    memcpy(vf[0], zero, 16); vi[0] = 0;
    error.clear();
    if (start >= 0) pc = uint32_t(start);
    pc &= 2047;
    Run r(*this);
    r.next = (pc + 1) & 2047;
    int left = -1;
    for (long n = 0; left && error.empty(); n++) {
        if (n > 4000000) { r.stop("the program does not end", 0); break; }
        uint32_t up; memcpy(&up, code + pc * 8 + 4, 4);
        r.after = (r.next + 1) & 2047;
        r.pair();
        if (left > 0) left--;
        else if (up >> 30 & 1) left = 1;                // the end, after one more
        if (!error.empty()) break;                      // pc stays where it happened
        pc = r.next; r.next = r.after;
    }
    // A branch in the last pair has its target in `next` and nobody to carry out the pair behind it: the next run goes on at the target.
    if (error.empty() && r.next != ((pc + 1) & 2047)) pc = r.next;
    for (const Event &e : r.events) if (e.time > r.now) r.now = e.time;
    for (uint32_t i = 0; i < r.sumCount; i++) r.now = std::max(r.now, r.sums[(r.sumFirst + i) & 7].time);
    r.arrive(r.now);                                    // what is under way still arrives
    cycles = r.now;
}

}  // namespace ps2
