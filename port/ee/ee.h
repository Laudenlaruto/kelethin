// A small interpreter of the PS2's main processor (EE): integer, FPU and the VU0 instructions the engine's math uses. It runs functions of the retail
// executable, as the reference for the code built for a PC. Not a console emulator: no devices, no interrupts, one function at a time.
// Floats follow what PCSX2 does by default: results are cut off (round towards zero), but div, sqrt and rsqrt round to nearest; no denormals, and what
// overflows becomes the largest number. The real FPU can differ from that in the last bit.
#ifndef EE_H
#define EE_H
#include <cstdint>
#include <cstddef>
#include <functional>
#include <string>
#include <unordered_map>

struct EE {
    struct Reg { uint64_t lo, hi; };
    uint8_t *mem;               // 32 MB
    Reg r[32];
    uint64_t hi, lo, hi1, lo1;
    float f[32];
    bool cond;
    float vf[32][4], acc[4], q;
    float vuData[256][4];       // VU0: its memory, integer registers and the constant I
    uint32_t vi[16];
    float vuI;
    uint32_t pc, last;
    uint64_t steps;
    const char *error;          // why the last call stopped, or 0

    static bool cutDivision;    // for a test: cut div.s off like everything else

    explicit EE(const char *elf);
    // Calls the function at `at`: integers and addresses in $a0.., floats in $f12.., as the game's compiler passes them.
    void call(uint32_t at, const uint64_t *ints, int nints, const float *floats, int nfloats);
    // The address of a function or variable by the name it has in the executable, 0 if there is none.
    uint32_t find(const char *name) const;
    // Stands in for a function of the game: called instead of it, with the arguments in r[4].. and f[12]..; what it leaves in r[2] or f[0] is the result.
    void instead(const char *function, std::function<void(EE &)> what);
    std::string text(uint32_t a);               // the text at an address
    uint64_t limit = 2000000;   // instructions in one call
    template <class T> T &at(uint32_t a) { return *(T *)(a >> 28 == 7 || a >> 28 == 1 ? device(a) : mem + (a & 0x3FFFFFF)); }
    // A second thread: it runs from `start` when it is woken, until it sleeps (the functions of the system for that have to be hooked, see reference/original.cpp)
    struct Thread {
        Reg r[32];
        uint64_t hi, lo, hi1, lo1;
        float f[32], vf[32][4], acc[4], q;
        uint32_t vi[16], pc, next;
        bool cond, started;
    };
    void wake(Thread &t);
    void sleep() { asleep = true; }             // from a hook: back to the one that woke it
private:
    char *path;
    bool asleep = false;
    uint8_t special[0x4000 + 0x10000 + 0x10000 + 0x2000];        // the scratchpad, the registers of the devices, the memory of the vector units, the registers of the graphics chip
    uint8_t *device(uint32_t a);
    void stored(uint32_t a);                    // after a write to a device
    void go(uint32_t &next);
    uint32_t shift = 0;                         // the shift amount register, in bytes
    uint32_t status = 0;                        // D_STAT
    uint64_t outside = 0;                       // how the caller rounds
    std::unordered_map<uint32_t, std::function<void(EE &)>> hooks;
    void step(uint32_t op, uint32_t &next, bool &skip);
    void vu(uint32_t op);
    void micro(uint32_t at);    // a program on the VU0: the ones the game loads with loadVU0Program, as far as the bones need
    void stop(const char *why) { if (!error) error = why; }
};
#endif
