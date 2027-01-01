// The programs of programs.cpp against the interpreter, with the game's own code and made-up models, pieces of the world and water. The code is read from the player's executable.
//   clang++ -std=c++20 -O2 -Wall -fwrapv -I. port/render/test/programs.cpp port/render/programs.cpp port/graphics/vu1.cpp -o build/port/test_programs && build/port/test_programs [iso/SLUS_205.65] [seed]
// Every line ends with a sum of what was left in the VU (registers, memory, packets): it has to be the same on all machines. In the last part the memory is full of anything,
// also of infinity and of what is no number; the interpreter does not know those, so there only the sums count. Of two operands that are no number the processor takes the first, and which one
// that is, is up to the compiler: to compare the last part, programs.cpp has to be compiled with -O0 on the ARM side. All that stands above it is the same with -O2, too.
#include "port/render/programs.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

#pragma STDC FP_CONTRACT OFF                    // the made-up numbers have to be the same everywhere, too
typedef uint32_t U;
static ps2::Vu1 vu, original, mine;             // vu: as it is before the program runs
static uint64_t state = 1;
static U any() { state ^= state << 13, state ^= state >> 7, state ^= state << 17; return U(state * 0x2545F4914F6CDD1Dull >> 32); }
static int from(int a, int b) { return a + int(any() % U(b - a + 1)); }
static bool chance(int percent) { return from(1, 100) <= percent; }
static float part(float size) { return float(from(-65536, 65536)) * (size / 65536); }

static void real(U q, int f, float v) { memcpy(vu.data + (q & 1023) * 16 + f * 4, &v, 4); }
static void whole(U q, int f, int v) { memcpy(vu.data + (q & 1023) * 16 + f * 4, &v, 4); }
static void wholes(U q, int x, int y, int z, int w) { whole(q, 0, x), whole(q, 1, y), whole(q, 2, z), whole(q, 3, w); }

static bool load(const char *file)
{
    FILE *fp = fopen(file, "rb");
    if (!fp) return false;
    static uint8_t elf[16 << 20];
    const size_t size = fread(elf, 1, sizeof elf, fp);
    fclose(fp);
    auto word = [&](size_t a) { U w = 0; if (a + 4 <= size) memcpy(&w, elf + a, 4); return w; };
    size_t at = 0;
    for (U i = 0, ph = word(28); i < (word(44) & 0xFFFF); i++, ph += 32)
        if (word(ph) == 1 && 0x31B79C - word(ph + 8) < word(ph + 16)) at = word(ph + 4) + 0x31B79C - word(ph + 8);
    int blocks = 0;
    for (; at && at < size && blocks < 8; at += 4) {                            // MPG blocks, between them only zeros
        const U w = word(at), n = w >> 16 & 255 ? w >> 16 & 255 : 256, to = w & 0xFFFF;
        if (!w) continue;
        if (w >> 24 != 0x4A || to + n > 2048 || at + 4 + n * 8 > size) break;
        memcpy(vu.code + to * 8, elf + at + 4, n * 8);
        at += n * 8, blocks++;
    }
    // the map's program goes to the end of the memory for code, as the game's loadProgram() has it
    at = 0;
    for (U i = 0, ph = word(28); i < (word(44) & 0xFFFF); i++, ph += 32)
        if (word(ph) == 1 && 0x334120 - word(ph + 8) < word(ph + 16)) at = word(ph + 4) + 0x334120 - word(ph + 8);
    if (!at || at + 0x330 > size) return false;
    memcpy(vu.code + 0x79A * 8, elf + at, 0x330);
    return blocks == 8;
}

static int failed = 0;
static U spareFrom, spareTo;                    // where the two rows before the first vertex go: the game never sends it, and what lies there is left over from the run before
struct Result {
    long runs = 0, packets = 0, differ = 0, memory = 0, refused = 0;
    uint64_t sum = 0xCBF29CE484222325ull;
    void take(const void *p, size_t bytes)
    {
        for (size_t i = 0; i + 4 <= bytes; i += 4) { U w; memcpy(&w, (const char *)p + i, 4); sum = (sum ^ w) * 0x100000001B3ull, sum ^= sum >> 29; }
    }
    void print(const char *name, bool compare)
    {
        const bool bad = compare && (differ || memory || !runs);
        printf("%s  %-44s %6ld runs, %6ld packets", !compare ? "    " : bad ? "FAIL" : "pass", name, runs, packets);
        if (compare) printf(", %ld differ, memory or registers in %ld", differ, memory);
        printf("   %016llx\n", (unsigned long long)sum);
        failed += bad;
    }
};
static void setup(int start)
{
    vu.run(start);
    if (!vu.error.empty()) printf("FAIL  program %02x: %s\n", unsigned(start), vu.error.c_str()), failed++;
}
// Lets both run and compares: every packet as it is when it is sent, and for the water what it keeps for the next row. `compare` off: only the program's sum
static void both(Result &r, int start, bool compare)
{
    std::vector<U> theirs, own;
    auto collect = [](ps2::Vu1 &v, std::vector<U> &all) {
        v.kick = [&v, &all](U a) {
            U tag[4]; memcpy(tag, v.data + a * 16, 16);
            const U words = 4 + (tag[0] & 0x7FFF) * (tag[1] >> 28) * 4;
            if (words == 4) return;                                             // the empty one that the original waits with
            all.push_back(a), all.push_back(words);
            for (U i = 0; i < words && i < 4096; i++) { U w; memcpy(&w, v.data + ((a * 16 + i * 4) & 16383), 4); all.push_back(w); }
        };
    };
    mine = vu, collect(mine, own);
    const bool here = render::program(mine, start);
    r.runs++, r.refused += !here, r.packets += !own.empty();
    r.take(own.data(), own.size() * 4), r.take(mine.data, sizeof mine.data), r.take(mine.vf, sizeof mine.vf), r.take(mine.vi, sizeof mine.vi);
    if (compare) {
        original = vu, collect(original, theirs);
        original.run(start);
        r.take(theirs.data(), theirs.size() * 4);
        if (!here || !original.error.empty() || theirs != own) {
            size_t at = 0;
            while (at < theirs.size() && at < own.size() && theirs[at] == own[at]) at++;
            if (r.differ++ < 3) printf("      program %02x: %zu/%zu words, at %zu %08x/%08x %s\n", unsigned(start), own.size(), theirs.size(), at, at < own.size() ? own[at] : 0, at < theirs.size() ? theirs[at] : 0, original.error.c_str());
        }
        bool same = true;
        if (start == 0x38) {
            // the original's clip loop uses 24 and 26 for itself; what it leaves there reaches only bits that the GS does not read
            const bool clipped = vu.vi[13] && int16_t(vu.vi[9]) <= 0;
            for (int i : {21, 22, 23, 24, 25, 26, 27, 28, 29, 31}) same &= (clipped && (i == 24 || i == 26)) || !memcmp(original.vf[i], mine.vf[i], 16);
            same &= original.vi[4] == mine.vi[4] && original.vi[9] == mine.vi[9];
        }
        // what the programs that come later read of the registers
        if (start == 0x2C || start == 0x2E) same &= !memcmp(original.vf[14], mine.vf[14], 16) && !memcmp(original.vf[20], mine.vf[20], 16) && original.vi[4] == mine.vi[4] && original.vi[9] == mine.vi[9];
        if (start == 0x30) same &= !memcmp(original.vf[1], mine.vf[1], 64) && original.vi[4] == mine.vi[4];
        if (start == 0x79C) same &= !memcmp(original.vf[26], mine.vf[26], 16) && original.vi[11] == mine.vi[11] && original.vi[12] == mine.vi[12];
        for (U q = spareFrom; q < spareTo; q++) memcpy(original.data + q * 16, mine.data + q * 16, 16);
        same &= !memcmp(original.data, mine.data, sizeof mine.data);
        if (!same && r.memory++ < 3)
            for (int q = 0, n = 0; q < 1024 && n < 3; q++)
                if (memcmp(original.data + q * 16, mine.data + q * 16, 16)) {
                    U a[4], b[4]; memcpy(a, mine.data + q * 16, 16), memcpy(b, original.data + q * 16, 16), n++;
                    printf("      program %02x: memory %03x: %08x %08x %08x %08x / %08x %08x %08x %08x\n", unsigned(start), unsigned(q), a[0], a[1], a[2], a[3], b[0], b[1], b[2], b[3]);
                }
    }
    const auto before = vu.kick;
    vu = mine, vu.kick = before;
}

// What the game itself writes into the VU's memory (lightvu0.cpp), behind the program that clears it
static void begin()
{
    setup(0);
    const float n = float(from(0, 120));
    for (int f = 0; f < 4; f++) real(1020, f, 8388608.0f + (f < 3 ? n : 128)), real(1021, f, 8388608.0f);
}
// A view: turned a little, moved away; x and y in half pixels times w, z times 2^50 as in the game. `near`: some vertices are behind it
static void view(U q, bool near, bool wide)
{
    for (int r = 0; r < 4; r++) {
        const float w = r < 3 ? part(1.2f) : near ? float(from(0, 1) * from(-40, 400)) : float(from(600, 3000));
        real(q + r, 0, r < 3 ? part(900) : part(300000)), real(q + r, 1, r < 3 ? part(900) : part(200000)), real(q + r, 2, (r < 3 ? part(0.5f) : float(from(1, 1500))) * 0x1p50f), real(q + r, 3, w);
    }
    if (wide)
        for (int r = 0; r < 4; r++)
            for (int f = 0; f < 4; f++) whole(q + r, f, int((any() & 0x807FFFFF) | U(from(chance(20) ? 0 : 60, chance(20) ? 254 : 190)) << 23));
}

// The places in the strip, the further copies behind them and the tags; `behind` is where those copies go. Every place of the strip is written once
static void places(U rows, U behind, int vertices, bool reflects)
{
    const int step = reflects ? 4 : 3, base = reflects, most = reflects ? 60 : 80, strip = from(vertices, most < 3 * vertices ? most : 3 * vertices), spare = base + step * strip;
    int order[80], first[80], copies[80], copyCount = 0;
    for (int i = 0; i < strip; i++) order[i] = i;
    for (int i = 0; i < strip - 1; i++) { const int k = from(i, i + 6 < strip ? i + 6 : strip - 1), t = order[i]; order[i] = order[k], order[k] = t; }
    for (int i = 0; i < strip; i++) i < vertices ? first[i] = order[i] : copies[copyCount++] = order[i];
    auto mark = [] { return chance(20) ? 0x8000 : 0; };
    for (int r = 0; r < vertices + 2; r++) {
        const bool has = r > 5 && copyCount && chance(80);
        wholes(rows + r, r < 2 ? spare : (base + step * first[r - 2]) | mark(), has ? base + step * first[from(0, r - 6)] : spare, has ? (base + step * copies[--copyCount]) | mark() : spare, 0);
    }
    const int k = (copyCount + 1) / 2;
    wholes(behind, k, 0, 0, 0);
    for (int r = 1; r <= k; r++) {
        int p[4];
        for (int i = 0; i < 4; i += 2) p[i] = base + step * first[from(0, vertices - 1)], p[i + 1] = copyCount ? (base + step * copies[--copyCount]) | mark() : spare;
        wholes(behind + r, p[0], p[1], p[2], p[3]);
    }
    wholes(behind + k + 1, 0x8000 | strip, reflects ? 0x40AE4000 : 0x30AE4000, reflects ? 0x41F3 : 0x413, 0);
    if (reflects) wholes(behind + k + 2, 0x8000 | strip, 0x41AE4000, 0x413F, 0);
    // the texture coordinates are there when the packet is sent
    const U P = vu.top == 0x27B ? 0x181 : 0x2FC;
    spareFrom = P + U(step * strip), spareTo = spareFrom + U(step);
    for (int i = 0; i < strip; i++) wholes(P + step * i, from(0, 4095), from(0, 4095), from(0, 4095), from(0, 4095));
}
static void corners(U T, int n, int size)
{
    for (int i = 0; i < n + 2; i++) chance(3) ? wholes(T + i, 0, 0, 0, 0) : wholes(T + i, from(-size, size), from(-size, size), from(-size, size), from(-size, size));
    for (int i = 0; i < n; i++) wholes(T + n + i, from(-128, 127) * 256, from(-128, 127) * 256, from(-128, 127) * 256, from(-128, 127) * 256);
}
static void otherHalf() { vu.top = vu.top == 0x100 ? 0x27B : 0x100; }

static void models(int start, bool wide, const char *name)
{
    Result r;
    vu.top = 0x100;
    for (int i = 0; i < 1500; i++) {
        begin();
        const bool near = chance(40);
        view(vu.top, near, wide), vu.itop = uint16_t(from(0, 1)), setup(0x02);
        for (int q = 0; q < 3; q++) for (int f = 0; f < 4; f++) real(vu.top + U(q), f, part(1));
        setup(0x10);
        for (int q = 0; q < 5; q++) for (int f = 0; f < 4; f++) whole(vu.top + U(q), f, from(chance(20) ? -128 : 0, chance(20) ? 400 : 128));
        setup(0x24);
        whole(vu.top, 0, 64);
        for (int q = 1; q <= 192; q++) {
            for (int f = 0; f < 3; f++) whole(vu.top + U(q), f, from(-4096, 4096));
            whole(vu.top + U(q), 3, from(-640, 640));
        }
        setup(0x3A), setup(0x0C);
        for (int piece = 0; piece < 3; piece++) {
            otherHalf();
            const bool reflects = start == 0x44;
            const int n = from(3, 41);
            const U T = vu.top;
            corners(T, n, chance(10) ? 32767 : 1500);
            U bone = T + 3 * U(n) + 2;
            auto some = [] { return from(0, 63) * 4; };
            for (int left = n + 2; left > 0;) {                                 // the last ones with one bone: the two rounds behind the last vertex belong to them
                if (left <= 3 || chance(40)) {
                    const int run = left <= 8 ? left : from(1, left - 3);
                    wholes(bone++, some(), 255, 255, run), left -= run;
                } else if (chance(60)) {
                    const int w = from(0, 255);
                    wholes(bone++, some(), w, some(), 255 - w), left--;
                } else {
                    const int a = from(1, 120), b = from(1, 100), c = from(0, 254 - a - b);
                    wholes(bone++, some(), a, some(), b), wholes(bone++, some(), c, chance(40) ? 255 : some(), 255 - a - b - c), left--;
                }
            }
            places(T + 2 * U(n), bone, n, reflects);
            vu.itop = uint16_t(n);
            both(r, start, true);
        }
    }
    r.print(name, true);
}

static void world(int start, bool wide, int lights, const char *name)
{
    Result r;
    vu.top = 0x100;
    for (int i = 0; i < 1500; i++) {
        begin();
        view(vu.top, chance(40), wide);
        for (int q = 4; q < 6; q++) for (int f = 0; f < 4; f++) real(vu.top + U(q), f, q == 5 && f > 1 ? 192 + part(40) : part(6));
        vu.itop = uint16_t(from(0, 1)), setup(0x16);
        for (int q = 0; q < 4; q++) for (int f = 0; f < 4; f++) whole(vu.top + U(q), f, from(lights == 2 ? -128 : 0, lights == 2 ? 30 : 200));
        setup(0x0E);
        const int soft = from(0, 4), hard = from(0, 4 - soft);                  // first those that care for the angle, last those that do not, unused ones between them
        for (int f = 0; f < 4; f++) {
            const bool a = f < soft, used = lights && (a || f >= 4 - hard);
            const float radius = float(from(50, 900));
            real(vu.top, f, a ? float(from(0, 99)) / 100 : float(from(10, 20)) / 10);
            for (U q = 1; q < 4; q++) real(vu.top + q, f, used ? part(200) : 0);
            real(vu.top + 4, f, used ? radius * radius / 16 : 0), real(vu.top + 5, f, used ? float(from(1, 200)) * -0.0005f : 0);
        }
        setup(0x04);
        for (int piece = 0; piece < 3; piece++) {
            otherHalf();
            const int n = from(3, 41);
            corners(vu.top, n, chance(10) ? 32767 : 2500);
            places(vu.top + 2 * U(n), vu.top + 3 * U(n) + 2, n, start == 0x48);
            vu.itop = uint16_t(n);
            both(r, start, true);
        }
    }
    r.print(name, true);
}

static void water(bool wide, const char *name)
{
    Result r;
    spareFrom = spareTo = 0;
    for (int i = 0; i < 60; i++) {
        begin();
        view(0, chance(40), wide);
        wholes(4, 0x803E, 0x20AE4000, 0x43, 0), real(4, 3, float(from(8, 64)));
        vu.itop = uint16_t(i & 1), setup(0x36);
        for (int row = 0; row < 33; row++) {
            const U at = U(row % 3) * 0x12C;
            for (U q = 0; q < 34; q++) { const int h = from(-3000, 3000); wholes(at + q, h, h, h, h); }
            vu.itop = uint16_t(at);
            both(r, 0x38, true);
        }
    }
    r.print(name, true);
}

static void particles(bool lines, bool wide, const char *name)
{
    Result r;
    spareFrom = spareTo = 0;
    vu.top = 0x100;
    for (int i = 0; i < 400; i++) {
        begin();
        const U T = vu.top;
        view(T, chance(40), wide);                      // in this one x, y and z reach from -w to w
        if (!wide)
            for (U q = 0; q < 4; q++) for (int k = 0; k < 3; k++) real(T + q, k, q < 3 ? part(2) : part(1500));
        wholes(T + 4, 32, 0, 0, 0), real(T + 4, 3, float(from(0, 2000)));
        static const float fixed[2][4] = {{800, 400, 0x1p61f, 1}, {526336, 526336, 0x1p65f + 0x1p61f, 0}};
        for (U q = 0; q < 2; q++) for (int k = 0; k < 4; k++) real(T + 5 + q, k, fixed[q][k]);
        wholes(T + 7, 0x801E, 0x50AB4000, 0x43431, 0), wholes(T + 8, 0x801E, 0x4024C000, 0x4141, 0), wholes(T + 9, 0, 0, 0, 0);
        for (U k = 0; k < 32; k++) {
            const U q = T + 10 + k * 4;
            wholes(q, from(0, 1024), from(0, 1024), 0, 0), real(q, 2, part(0.5f)), real(q, 3, part(3));
            if (lines) real(q, 0, part(0.5f));
            wholes(q + 1, from(0, 1024), from(0, 1024), 0, 0), real(q + 1, 3, part(40));
            for (int c = 0; c < 4; c++) real(q + 2, c, 8388608.0f + float(from(0, 255))), real(q + 3, c, part(8));
        }
        setup(0x14);
        if (lines) setup(0x22);
        for (int list = 0; list < 6; list++) {
            const U at = list & 1 ? 0x240 : 0x80;
            for (U k = 0; k < 30; k++) {
                const bool none = chance(10);
                wholes(at + 2 * k, none ? 0 : from(-3000, 3000), none ? 0 : from(-3000, 3000), none ? 0 : from(-3000, 3000), none ? 0 : from(0, 2000));
                wholes(at + 2 * k + 1, none ? 0 : from(-32768, 32767), none ? 0 : from(-32768, 32767), none ? 0 : from(-32768, 32767), none ? 0 : 4 * from(0, 31));
            }
            vu.itop = uint16_t(at), otherHalf();
            both(r, list & 2 ? 0x17 : 0x18, true);
        }
    }
    r.print(name, true);
}

static void pose(U T)
{
    wholes(T, from(1, 64), from(0, 9), 0, 0);
    for (U q = 1; q <= 192; q++) wholes(T + q, from(-32768, 32767), from(-32768, 32767), from(-32768, 32767), from(-32768, 32767));
}
static void bones(bool wide, const char *name)
{
    Result r;
    spareFrom = spareTo = 0;
    vu.top = 0x100;
    for (int i = 0; i < 400; i++) {
        begin();
        view(vu.top, chance(40), wide), vu.itop = uint16_t(from(0, 1)), setup(0x02);
        if (chance(20)) { both(r, 0x1E, true); continue; }
        otherHalf(), pose(vu.top), both(r, 0x3A, true);
        both(r, 0x0C, true);
    }
    r.print(name, true);
}
static void shadows(bool wide, const char *name)
{
    Result r;
    spareFrom = spareTo = 0;
    vu.top = 0x100;
    for (int i = 0; i < 400; i++) {
        begin();
        const bool posed = chance(80);
        pose(vu.top), both(r, 0x3A, true);
        view(0x300, chance(40), wide), wholes(0x304, 0x8000, 0x41AB4000, 0x5353, 0), wholes(0x305, 0, 0, 0, 0), real(0x305, 0, part(4));
        vu.itop = 0x300, both(r, posed ? 0x2C : 0x2E, true);
        for (int list = from(1, 5), half = 0; list > 0; list--, half ^= 0x100) {
            const int n = from(1, 45);
            wholes(U(0x200 + half), n, 0, 0, 0);
            for (int k = 1; k <= n; k++) wholes(U(0x200 + half + k), from(-32768, 32767), from(-32768, 32767), from(-32768, 32767), from(-128, 127) * 256 + 4 * from(0, posed ? int(mine.data[1023 * 16 + 8]) - 1 : 63));
            both(r, 0x30, true);
        }
    }
    r.print(name, true);
}
static void map(bool wide, const char *name)
{
    Result r;
    spareFrom = spareTo = 0;
    for (int i = 0; i < 300; i++) {
        begin();
        const int width = from(1, 30);
        const float size = wide ? 900 : 12;
        wholes(0, 0, 0, 0, 0), wholes(1, 0, 0, 0, 0), wholes(2, 0, 0, 0, 0), wholes(3, 0, 0, 0, 0), wholes(4, 0, 0, 0, 0);
        for (int f = 0; f < 2; f++) real(0, f, 2048 + part(1200)), real(1, f, part(size)), real(2, f, part(size));
        real(3, 0, 9.9f), real(4, 1, 9.9f);
        wholes(5, (width - 1) | 0x8000, int(0xC0AE4000), 0x31531531, 0x5315), wholes(6, width, 0, 0, 0);
        for (int k = 0; k < 8; k++) {
            int c[4] = {0, 3, 6, 9};
            auto swap = [&](int a, int b) { const int t = c[a]; c[a] = c[b], c[b] = t; };
            if (k & 1) swap(0, 2), swap(3, 1);
            if (k & 2) swap(0, 1), swap(2, 3);
            if (k & 4) swap(1, 2);
            wholes(U(7 + k), c[0], c[1], c[2], c[3]);
        }
        setup(0x79A);
        for (int row = 0, buffer = 0x200; row < 12; row++, buffer ^= 0x200) {
            for (int k = 0; k < width; k++) wholes(U(buffer + k), from(0, 255), from(0, 255), from(0, 9), from(0, 9));
            both(r, 0x79C, true);
        }
    }
    r.print(name, true);
}

// Any bits in memory and registers, often or seldom special ones: no machine calculates otherwise (but see above)
static void anything(int start, int often, const char *name)
{
    Result r;
    for (int i = 0; i < 1500; i++) {
        auto fill = [&](void *p, size_t words) {
            for (size_t k = 0; k < words; k++) {
                U w = any();
                if (from(1, 1000) > often) w = (w & 0x807FFFFF) | U(from(115, 140)) << 23;
                else if (chance(50)) w = (w & 0x80400001) | (chance(50) ? 0x7F800000 : 0);
                memcpy((char *)p + k * 4, &w, 4);
            }
        };
        fill(vu.data, 4096), fill(vu.vf, 128);
        for (uint16_t &n : vu.vi) n = uint16_t(any());
        vu.vi[9] = uint16_t(-i % 3);
        whole(1019, 3, 0);                                                      // no halo
        if (chance(80)) for (U q = 2 * 50; q < 1000; q++) if (chance(30)) whole(q, 3, from(0, 255)), whole(q, 2, chance(50) ? 255 : from(0, 255));
        vu.top = i & 1 ? 0x27B : 0x100, vu.itop = uint16_t(from(1, 60));
        both(r, start, false);
    }
    r.print(name, false);
}

int main(int argc, char **argv)
{
    if (!load(argc > 1 ? argv[1] : "iso/SLUS_205.65")) return printf("the game's programs are not there\n"), 1;
    if (argc > 2) state = strtoull(argv[2], nullptr, 0) | 1;
    models(0x42, false, "42 meshSkin");
    models(0x44, false, "44 refmeshSkin");
    world(0x46, false, 0, "46 worldMesh, no light");
    world(0x46, false, 1, "46 worldMesh, lights");
    world(0x46, false, 2, "46 worldMesh, negative lights");
    world(0x48, false, 0, "48 refworldMesh, no light");
    world(0x48, false, 1, "48 refworldMesh, lights");
    world(0x48, false, 2, "48 refworldMesh, negative lights");
    water(false, "38 drawWater");
    models(0x42, true, "42 numbers of every size");
    models(0x44, true, "44 numbers of every size");
    world(0x46, true, 1, "46 numbers of every size");
    world(0x48, true, 1, "48 numbers of every size");
    water(true, "38 numbers of every size");
    particles(false, false, "18 particleList"), particles(true, false, "18 particleList, lines");
    bones(false, "0C 1E 3A bones"), shadows(false, "2C 2E 30 shadows"), map(false, "79C a row of the map");
    bones(true, "0C 1E 3A numbers of every size"), shadows(true, "2C 2E 30 numbers of every size"), map(true, "79C a large map");
    particles(false, true, "18 numbers of every size"), particles(true, true, "18 numbers of every size, lines");
    begin(), whole(1019, 3, 1);
    const bool halo = render::program(vu, 0x42) || render::program(vu, 0x44);
    printf("%s  a halo is left to the interpreter\n", halo ? "FAIL" : "pass"), failed += halo;
    for (int start : {0x38, 0x42, 0x44, 0x46, 0x48})
        for (int often : {1000, 300, 3}) {
            char name[60];
            snprintf(name, sizeof name, "%02x anything, special in %d of 1000", unsigned(start), often);
            anything(start, often, name);
        }
    printf("%s: %d failed\n", failed ? "FAILED" : "ALL PASSED", failed);
    return failed != 0;
}
