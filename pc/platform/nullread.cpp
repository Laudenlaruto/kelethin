// Reads and writes at address 0 on x86-64 Linux (on the Mac: readZero in platform.cpp). The PS2 has memory there, nothing but zeros; what the game reads there is 0 and what it writes is lost.
//
// An instruction here can read, calculate and write at once, and sets flags. So it is not imitated: the processor carries it out after all, on other memory. The signal handler makes a copy of
// it whose operand is [rip + distance] instead of [register + ...], the distance being that to a piece of zeros, puts a jump back behind it and lets the thread go on there. No register has
// to be changed and put back, so it does not matter which ones the instruction uses or writes, and it takes one signal. What it writes is zeros again before the next one comes.
//
// The instructions without such an operand, rep movs and the like, are put together anew (strings). Left out, since no compiler makes them from a program like this and the C library does not
// use them on memory of others: comparing and searching string instructions, gather and scatter, xlat, saving the processor's state. These crash and are reported. And a handler of
// another signal must not read at 0 itself: it may have interrupted a copy.
#if defined(__linux__) && defined(__x86_64__)
#include "platform.h"

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <csignal>
#include <cstring>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <ucontext.h>
#include <unistd.h>

namespace {
constexpr uint64_t LOW = 0x10000;               // what counts as address 0 and a member behind it
constexpr int PLACES = 256, CODE = 64, ZEROS = 1024;

// Every thread has a place of its own for the copy and the zeros.
struct Place {
    std::atomic<int> owner;                     // the thread's number
    uint64_t original;                          // the instruction that the copy was made from
};
Place places[PLACES];
uint8_t *code, *zeros;                          // PLACES times CODE and ZEROS bytes
thread_local int mine = -1;

__attribute__((constructor(101))) void prepare()
{
    const size_t codes = PLACES * CODE, all = codes + PLACES * ZEROS;
    void *p = mmap(nullptr, all, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED || mprotect(p, codes, PROT_READ | PROT_WRITE | PROT_EXEC))
        return;                                 // a system that forbids it: every such read is a crash then
    code = (uint8_t *)p, zeros = code + codes;
}

int place()
{
    if (mine >= 0)
        return mine;
    const int me = int(syscall(SYS_gettid)), process = int(getpid());
    for (int i = 0; i < PLACES; i++)            // left by a thread that had the same number
        if (places[i].owner == me)
            return mine = i;
    for (int i = 0; i < PLACES; i++) {
        int owner = places[i].owner;
        if ((!owner || (syscall(SYS_tgkill, process, owner, 0) && errno == ESRCH)) && places[i].owner.compare_exchange_strong(owner, me))
            return mine = i;
    }
    return -1;
}

struct Instruction {
    int length = 0, prefixes = 0, modrm = 0, rest = 0;      // `modrm`: where the operand starts, `rest`: what follows it (immediate numbers)
    int opcode = 0, map = 0;                    // map 0: one byte, 1: 0f, 2: 0f 38, 3: 0f 3a, 5 and 6: AVX-512
    uint8_t rex = 0;                            // also of the longer prefixes: 8 W, 4 R, 2 X, 1 B
    bool narrow = false, repeat = false, otherRepeat = false, shortAddress = false, segment = false, vex = false, evex = false;
    bool string = false, absolute = false;      // no operand like the others: rep movs...; mov with a whole address in it
};

// How long the instruction is and where its parts are. False if it has no operand in memory that can be put elsewhere.
bool decode(const uint8_t *p, Instruction &i)
{
    int n = 0;
    for (;; n++) {
        const uint8_t b = p[n];
        if (b == 0x66) i.narrow = true;
        else if (b == 0xF3) i.repeat = true;
        else if (b == 0xF2) i.otherRepeat = true;
        else if (b == 0x67) i.shortAddress = true;
        else if (b == 0x64 || b == 0x65) i.segment = true;
        else if (b != 0xF0 && b != 0x2E && b != 0x36 && b != 0x3E && b != 0x26) break;
        if (n == 14)
            return false;
    }
    i.prefixes = n;
    if ((p[n] & 0xF0) == 0x40)
        i.rex = p[n++];
    if (p[n] == 0xC5) {
        i.vex = true, i.map = 1;
        i.rex = ~p[n + 1] >> 5 & 4;
        n += 2;
    } else if (p[n] == 0xC4 || p[n] == 0x62) {
        i.vex = true, i.evex = p[n] == 0x62;
        i.map = p[n + 1] & 31;
        if (i.evex && (i.map &= 15) > 7)
            return false;
        i.rex = (~p[n + 1] >> 5 & 7) | (p[n + 2] >> 4 & 8);
        n += i.evex ? 4 : 3;
        if (i.map < 1 || i.map == 4 || i.map > (i.evex ? 6 : 3))
            return false;
    } else if (p[n] == 0x0F) {
        i.map = 1, n++;
        if (p[n] == 0x38) i.map = 2, n++;
        else if (p[n] == 0x3A) i.map = 3, n++;
    }
    const int op = i.opcode = p[n++];
    const int reg = p[n] >> 3 & 7, whole = i.narrow && !(i.rex & 8) ? 2 : 4;            // `whole`: an immediate number as large as the instruction's others
    int immediate = 0;
    if (i.map == 0) {
        if (op >= 0xA0 && op <= 0xA3) {
            i.absolute = true, i.modrm = n, i.length = n + (i.shortAddress ? 4 : 8);
            return !i.segment;
        }
        if (op == 0xA4 || op == 0xA5 || (op >= 0xAA && op <= 0xAD)) {
            i.string = true, i.length = n;
            return !i.segment && !i.shortAddress && !i.otherRepeat;
        }
        if (op == 0x69 || op == 0x81 || op == 0xC7) immediate = whole;
        else if (op == 0x6B || op == 0x80 || op == 0x83 || op == 0xC0 || op == 0xC1 || op == 0xC6) immediate = 1;
        else if (op == 0xF6) immediate = reg < 2;
        else if (op == 0xF7) immediate = reg < 2 ? whole : 0;
        else if (op == 0xFF) {
            if (reg >= 2 && reg <= 5)
                return false;                   // a jump or call to what stands there, so to 0
        } else if (op == 0x8F) {
            if (reg)
                return false;
        } else if (!((op < 0x40 && (op & 7) < 4) || op == 0x63 || (op >= 0x84 && op <= 0x8E) || (op >= 0xD0 && op <= 0xD3) || (op >= 0xD8 && op <= 0xDF) || op == 0xFE))
            return false;
    } else if (i.map == 1) {
        if ((op >= 0x70 && op <= 0x73) || op == 0xC2 || (op >= 0xC4 && op <= 0xC6) || (!i.vex && (op == 0xA4 || op == 0xAC || op == 0xBA)))
            immediate = 1;
        else if (!i.vex && (op < 0x0D || op == 0x0E || op == 0x0F || (op >= 0x30 && op < 0x38) || (op >= 0x80 && op < 0x90) || (op >= 0xA0 && op < 0xA3) || (op >= 0xA8 && op < 0xAB) || (op >= 0xC8 && op < 0xD0)))
            return false;
        else if (op == 0x77 || (!i.vex && op == 0xAE && reg != 2 && reg != 3 && reg != 7) || (!i.vex && op == 0xC7 && reg != 1))
            return false;
    } else if (i.map == 2) {
        if (i.vex && ((op >= 0x90 && op < 0x94) || (op >= 0xA0 && op < 0xA4) || op == 0xC6 || op == 0xC7))
            return false;                       // many addresses at once
    } else if (i.map == 3)
        immediate = 1;
    i.modrm = n;
    const int mod = p[n] >> 6, rm = p[n] & 7;
    if (mod == 3)
        return false;
    n++;
    const bool four = mod == 2 || (mod == 0 && (rm == 5 || (rm == 4 && (p[n] & 7) == 5)));
    n += (rm == 4) + (four ? 4 : mod);
    i.rest = n;
    i.length = n + immediate;
    return !i.segment && i.length <= 15;
}

// the processor's number of a register -> its place in the saved ones
constexpr int REGISTER[16] = {REG_RAX, REG_RCX, REG_RDX, REG_RBX, REG_RSP, REG_RBP, REG_RSI, REG_RDI, REG_R8, REG_R9, REG_R10, REG_R11, REG_R12, REG_R13, REG_R14, REG_R15};

uint64_t address(const uint8_t *p, const Instruction &i, const greg_t *r)
{
    const uint8_t *at = p + i.modrm;
    if (i.absolute) {
        uint64_t a = 0;
        memcpy(&a, at, i.length - i.modrm);
        return a;
    }
    const int mod = *at >> 6, rm = *at & 7;
    at++;
    uint64_t a = 0;
    bool base = true;
    if (rm == 4) {
        const int sib = *at++, index = (sib >> 3 & 7) | (i.rex & 2) << 2;
        if (index != 4)
            a += uint64_t(r[REGISTER[index]]) << (sib >> 6);
        base = mod || (sib & 7) != 5;
        if (base)
            a += r[REGISTER[(sib & 7) | (i.rex & 1) << 3]];
    } else if (mod == 0 && rm == 5)
        a += uint64_t(p) + i.length, base = false;
    else
        a += r[REGISTER[rm | (i.rex & 1) << 3]];
    if (mod == 1)
        a += int64_t(int8_t(*at));
    else if (mod == 2 || !base) {
        int32_t d;
        memcpy(&d, at, 4);
        a += int64_t(d);
    }
    return i.shortAddress ? uint32_t(a) : a;
}

struct Writer {
    uint8_t *at;
    void bytes(const void *p, int n) { memcpy(at, p, n), at += n; }
    void byte(int b) { *at++ = uint8_t(b); }
    template <class T> void number(T v) { bytes(&v, sizeof v); }
    void load(int reg, uint64_t v) { byte(0x48), byte(0xB8 + reg), number(v); }         // mov reg, v: changes no flags
    void jump(uint64_t to) { byte(0xFF), byte(0x25), number(0), number(to); }           // through the eight bytes behind it, so without a register
};

// rep movs, rep stos, lods. What lies at 0 is taken care of here: a side of movs that is real memory is still read or written by the processor, which may find that it is not so real.
bool strings(const uint8_t *p, const Instruction &i, greg_t *r, Writer w)
{
    const int size = !(i.opcode & 1) ? 1 : i.rex & 8 ? 8 : i.narrow ? 2 : 4;
    const bool down = r[REG_EFL] & 0x400;
    const bool load = i.opcode >= 0xAC, store = i.opcode == 0xAA || i.opcode == 0xAB;
    const bool from = !store && uint64_t(r[REG_RSI]) < LOW, to = !load && uint64_t(r[REG_RDI]) < LOW;
    if (!from && !to)
        return false;
    uint64_t n = i.repeat ? r[REG_RCX] : 1;
    for (int k : {from ? REG_RSI : -1, to ? REG_RDI : -1})                              // as far as they stay below LOW
        if (k >= 0)
            n = std::min<uint64_t>(n, down ? r[k] / size + 1 : (LOW - r[k] + size - 1) / size);
    const int64_t way = int64_t(n) * (down ? -size : size);
    const uint64_t left = i.repeat ? r[REG_RCX] - n : 0, next = uint64_t(p) + (left ? 0 : i.length);
    if (from) r[REG_RSI] += way;
    if (to) r[REG_RDI] += way;
    if (load || store || (from && to)) {
        if (load)
            r[REG_RAX] &= size == 1 ? ~0xFFll : size == 2 ? ~0xFFFFll : 0;
        if (i.repeat) r[REG_RCX] = left;
        r[REG_RIP] = next;
        return true;
    }
    r[REG_RIP] = greg_t(w.at);
    const uint64_t a = r[REG_RAX], c = i.repeat ? left : r[REG_RCX];
    r[REG_RAX] = 0, r[REG_RCX] = n;
    if (size == 2) w.byte(0x66);
    w.byte(0xF3);
    if (size == 8) w.byte(0x48);
    w.byte((from ? 0xAA : 0xAC) + (size > 1));                                          // zeros to the one side, or the other side read and forgotten
    w.load(0, a), w.load(1, c);
    w.jump(next);
    return true;
}
}

// A signal's context: if the instruction reads or writes at address 0, the thread goes on with it as said above.
bool finishAtZero(const void *signal, void *context)
{
    const siginfo_t *info = (const siginfo_t *)signal;
    greg_t *r = ((ucontext_t *)context)->uc_mcontext.gregs;
    const uint64_t at = uint64_t(info->si_addr), pc = r[REG_RIP];
    const bool missing = r[REG_TRAPNO] == 14;   // no memory there. Or 13: an address that is not a multiple of 16 where it has to be; the system does not say which address then.
    if (uint64_t(r[REG_RSP]) < LOW)             // that is no pointer of the game's: the stack is gone
        return false;
    if (!code || pc < LOW || (pc >= uint64_t(code) && pc < uint64_t(zeros)) || (missing ? at >= LOW || (r[REG_ERR] & 16) : r[REG_TRAPNO] != 13))
        return false;
    const uint8_t *p = (const uint8_t *)pc;
    Instruction i;
    if (!decode(p, i))
        return false;
    const int k = place();
    if (k < 0)
        return false;
    uint8_t *to = code + k * CODE, *nothing = zeros + k * ZEROS;
    places[k].original = pc;
    Writer w{to};
    if (i.string)
        return missing && strings(p, i, r, w);

    // Is it this operand, or the stack of a push? (AVX-512 counts short distances in units of up to 64 bytes.)
    const uint64_t a = address(p, i, r);
    if (missing ? a - at + (i.evex ? 0x4000 : 0x400) >= (i.evex ? 0x8000 : 0x800) : a >= LOW)
        return false;
    if (i.map == 1 && !i.vex && (i.opcode == 0xA3 || i.opcode == 0xAB || i.opcode == 0xB3 || i.opcode == 0xBB)) {         // the number of a bit, which may lie far behind the operand
        const int64_t bit = r[REGISTER[(p[i.modrm] >> 3 & 7) | (i.rex & 4) << 1]];
        if (uint64_t(i.rex & 8 ? bit : i.narrow ? int16_t(bit) : int32_t(bit)) >= (ZEROS - 8) * 8)
            return false;
    }
    memset(nothing, 0, ZEROS);
    for (int n = 0; n < i.prefixes; n++)
        if (p[n] != 0x67)                       // the distance below is not one of a short address
            w.byte(p[n]);
    if (i.absolute) {
        w.bytes(p + i.prefixes, i.modrm - 1 - i.prefixes);
        w.byte(i.opcode - 0xA0 + (i.opcode < 0xA2 ? 0x8A : 0x86));                       // the same with an operand
        w.byte(5);
        i.rest = i.length;
    } else {
        w.bytes(p + i.prefixes, i.modrm - i.prefixes);
        w.byte((p[i.modrm] & 0x38) | 5);
    }
    w.number(int32_t(nothing - (w.at + 4 + i.length - i.rest)));
    w.bytes(p + i.rest, i.length - i.rest);
    if (w.at - to > 15)
        return false;                           // longer than the processor allows
    w.jump(pc + i.length);
    r[REG_RIP] = greg_t(to);
    return true;
}

uint64_t instructionOf(uint64_t pc)
{
    return code && pc >= uint64_t(code) && pc < uint64_t(zeros) ? places[(pc - uint64_t(code)) / CODE].original : pc;
}
#endif
