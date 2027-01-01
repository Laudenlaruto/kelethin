// Tests chain.cpp alone: the VU and the GS are stand-ins that only write down what they are given.
//   clang++ -std=c++20 -O2 -Wall -I. port/graphics/test_chain.cpp port/graphics/chain.cpp -o build/port/test_chain && build/port/test_chain
#include "ps2draw.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
using namespace ps2;

struct Run { int start; uint32_t top, itop, first; };        // first: the first word of the VU's memory at that moment
static std::vector<Run> ran;
static std::vector<std::vector<uint8_t>> gifs;
void Vu1::run(int start) { uint32_t w; memcpy(&w, data, 4); ran.push_back({start, top, itop, w}); }
// Takes one packet of a single tag at a time
size_t Gs::gif(const uint8_t *data, size_t quadwords)
{
    size_t n = std::min<size_t>(quadwords, 1 + (data[0] | (data[1] & 0x7F) << 8));
    gifs.emplace_back(data, data + n * 16);
    return n;
}

static int bad = 0, checks = 0;
#define CHECK(e) do { checks++; if (!(e)) { bad++; printf("line %d: %s\n", __LINE__, #e); } } while (0)

typedef std::vector<uint32_t> Words;
static uint32_t code(int cmd, int num, int imm) { return (uint32_t)cmd << 24 | (num & 0xFF) << 16 | imm; }
enum { S = 0, V2 = 4, V3 = 8, V4 = 12, B32 = 0, B16 = 1, B8 = 2, B5 = 3, MASKED = 16, USN = 0x4000, FLG = 0x8000 };
static uint32_t unpack(int format, int num, int imm) { return code(0x60 | format, num, imm); }

struct Bench {
    Gs gs;
    Vu1 vu;
    Chain c{gs, vu};
    std::map<uint32_t, Words> blocks;       // the memory: blocks at their addresses
    Bench()
    {
        ran.clear(); gifs.clear();
        memset(vu.data, 0xEE, sizeof vu.data);
        c.memory = [this](uint32_t a) -> const uint8_t * {
            auto b = blocks.upper_bound(a);
            if (b == blocks.begin()) return nullptr;
            --b;
            return a - b->first < b->second.size() * 4 ? (const uint8_t *)b->second.data() + (a - b->first) : nullptr;
        };
    }
    void put(const Words &w) { c.words(w.data(), w.size()); }
    uint32_t at(int q, int f) { uint32_t v; memcpy(&v, vu.data + q * 16 + f * 4, 4); return v; }
    bool is(int q, uint32_t x, uint32_t y, uint32_t z, uint32_t w) { return at(q, 0) == x && at(q, 1) == y && at(q, 2) == z && at(q, 3) == w; }
    bool untouched(int q) { return is(q, 0xEEEEEEEE, 0xEEEEEEEE, 0xEEEEEEEE, 0xEEEEEEEE); }
    bool clean() { for (auto &s : c.unknown) printf("  unknown: %s\n", s.c_str()); return c.unknown.empty() && c.waiting.empty(); }
};

static void formats()
{
    Bench b;
    b.put({unpack(S | B32, 2, 0), 5, 6,   unpack(S | B16, 3, 2), 0xFFFE0001, 0x00007FFF,   unpack(S | B8, 2, 5), 0x0000FF80,   unpack(S | B8, 2, 7 | USN), 0x0000FF80});
    CHECK(b.is(0, 5, 5, 5, 5) && b.is(1, 6, 6, 6, 6));
    CHECK(b.is(2, 1, 1, 1, 1) && b.is(3, -2, -2, -2, -2) && b.is(4, 0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF));
    CHECK(b.is(5, -128, -128, -128, -128) && b.is(6, -1, -1, -1, -1) && b.is(7, 128, 128, 128, 128) && b.is(8, 255, 255, 255, 255));
    b.put({unpack(V2 | B32, 1, 10), 1, 2,   unpack(V2 | B16, 2, 11), 0xFFFF0003, 0x00050004,   unpack(V2 | B8, 3, 13), 0xFC030201, 0x00000605});
    CHECK(b.is(10, 1, 2, 1, 2) && b.is(11, 3, -1, 3, -1) && b.is(12, 4, 5, 4, 5));
    CHECK(b.is(13, 1, 2, 1, 2) && b.is(14, 3, -4, 3, -4) && b.is(15, 5, 6, 5, 6));
    b.put({unpack(V3 | B32, 2, 20), 1, 2, 3, 4, 5, 6,   unpack(V3 | B16, 1, 22 | USN), 0x00020001, 0x00098003,   unpack(V3 | B8, 2, 23), 0x04030201, 0x00070605});
    CHECK(b.is(20, 1, 2, 3, 4) && b.is(21, 4, 5, 6, 0) && b.is(22, 1, 2, 0x8003, 9) && b.is(23, 1, 2, 3, 4) && b.is(24, 4, 5, 6, 7));
    b.put({unpack(V4 | B32, 1, 30), 1, 2, 3, 4,   unpack(V4 | B16, 1, 31), 0x80000001, 0x7FFFFFFF,   unpack(V4 | B8, 1, 32 | USN), 0x80FF0201,   unpack(V4 | B5, 2, 33), 0x7C1F8021});
    CHECK(b.is(30, 1, 2, 3, 4) && b.is(31, 1, -32768, -1, 32767) && b.is(32, 1, 2, 255, 128) && b.is(33, 8, 8, 0, 128) && b.is(34, 248, 0, 248, 0));
    CHECK(b.c.unpacks == 14 && b.clean());
    // num 0 is 256, and the memory is a ring; bit 31 (interrupt) is ignored
    Words w = {0x80000000 | unpack(S | B32, 0, 1000)};
    for (int i = 0; i < 256; i++) w.push_back(1000 + i);
    w.push_back(code(0x07, 0, 0x1234));
    b.put(w);
    CHECK(b.at(1000, 0) == 1000 && b.at(1023, 3) == 1023 && b.at(0, 0) == 1024 && b.at(231, 1) == 1255 && b.untouched(232) && b.c.mark == 0x1234 && b.clean());
}

static void cyclesAndMasks()
{
    Bench b;
    b.put({code(1, 0, 0x0204), unpack(S | B32, 5, 0), 1, 2, 3, 4, 5});             // CL 4, WL 2: two written, two left out
    CHECK(b.at(0, 0) == 1 && b.at(1, 0) == 2 && b.untouched(2) && b.untouched(3) && b.at(4, 0) == 3 && b.at(5, 0) == 4 && b.untouched(6) && b.at(8, 0) == 5 && b.untouched(9));
    // CL 1, WL 3: one with data, two filled: from the row for the second, from the column (C2) for the third; w of the first is protected
    b.put({code(0x20, 0, 0), 0x00AA55C0, code(0x30, 0, 0), 10, 11, 12, 13, code(0x31, 0, 0), 20, 21, 22, 23});
    b.put({code(1, 0, 0x0301), unpack(MASKED | V4 | B32, 4, 100), 1, 2, 3, 4, 5, 6, 7, 8});
    CHECK(b.is(100, 1, 2, 3, 0xEEEEEEEE) && b.is(101, 10, 11, 12, 13) && b.is(102, 22, 22, 22, 22) && b.is(103, 5, 6, 7, 0xEEEEEEEE) && b.untouched(104) && b.clean());
    // CL 1, WL 6 with the mask for write 4 = column: 4, 5 and 6 share it
    b.put({code(0x20, 0, 0), 0xAA555500, code(1, 0, 0x0601), unpack(MASKED | S | B32, 6, 110), 77});
    CHECK(b.is(110, 77, 77, 77, 77) && b.is(112, 10, 11, 12, 13) && b.is(113, 23, 23, 23, 23) && b.is(115, 23, 23, 23, 23) && b.clean());
    // CL 0: only filling, no data at all
    b.put({code(0x20, 0, 0), 0x55555555, code(1, 0, 0x0100), unpack(MASKED | V4 | B32, 2, 120), code(1, 0, 0x0101)});
    CHECK(b.is(120, 10, 11, 12, 13) && b.is(121, 10, 11, 12, 13) && b.c.cycle == 0x0101 && b.clean());
    // without a mask bit the mask does nothing; modes add the row, mode 2 keeps the sum
    b.put({code(5, 0, 1), unpack(V4 | B8, 2, 130), 0xFF030201, 0});
    CHECK(b.is(130, 11, 13, 15, 12) && b.is(131, 10, 11, 12, 13) && b.c.row[0] == 10);
    b.put({code(5, 0, 2), unpack(V4 | B8, 2, 132), 0xFF030201, 0x01010101});
    CHECK(b.is(132, 11, 13, 15, 12) && b.is(133, 12, 14, 16, 13) && b.c.row[0] == 12 && b.c.row[3] == 13);
    b.put({unpack(V4 | B5, 1, 134), 1, unpack(MASKED | V4 | B32, 1, 135), 9, 9, 9, 9});      // V4-5 has no modes, nor has a field from the row
    CHECK(b.is(134, 8, 0, 0, 0) && b.is(135, 12, 14, 16, 13) && b.c.row[0] == 12 && b.clean());
    b.put({code(5, 0, 0), code(1, 0, 0x0201), unpack(S | B32, 2, 140), 7});         // filling without a mask is reported
    CHECK(b.at(141, 0) == 7 && b.c.unknown.size() == 1);
}

static void programs()
{
    Bench b;
    b.put({code(3, 0, 0x100), code(2, 0, 0x80), code(4, 0, 7), unpack(S | B32, 1, FLG | 2), 1, code(0x14, 0, 0x22)});
    b.put({code(0x10, 0, 0), unpack(S | B32, 1, FLG | 2), 2, code(0x17, 0, 0), code(4, 0, 9), code(0x11, 0, 0), code(0x13, 0, 0), code(6, 0, 0x8000)});
    b.put({unpack(S | B32, 1, FLG | 2), 3, code(0x15, 0, 0x7FF)});
    CHECK(b.at(0x102, 0) == 3 && b.at(0x182, 0) == 2 && (b.c.finish(), ran.size() == 3) && b.c.runs == 3);
    CHECK(ran[0].start == 0x22 && ran[0].top == 0x100 && ran[0].itop == 7);
    CHECK(ran[1].start == -1 && ran[1].top == 0x180 && ran[1].itop == 7);
    CHECK(ran[2].start == 0x7FF && ran[2].top == 0x100 && ran[2].itop == 9 && b.c.tops == 0x180 && b.c.dbf);
    b.put({code(3, 0, 0x40)});
    CHECK(b.c.tops == 0x180);
    b.put({code(2, 0, 0x10)});
    CHECK(b.c.tops == 0x40 && !b.c.dbf);
    b.put({code(0x4A, 2, 0x7FF), 1, 2, 3, 4});              // over the end of the program memory
    uint32_t w[2];
    memcpy(w, b.vu.code + 0x3FF8, 8); CHECK(w[0] == 1 && w[1] == 2);
    memcpy(w, b.vu.code, 8); CHECK(w[0] == 3 && w[1] == 4);
    Words all = {code(0x4A, 0, 0)};                         // num 0: 256 instructions
    for (int i = 0; i < 512; i++) all.push_back(i);
    b.put(all);
    memcpy(w, b.vu.code + 2040, 8); CHECK(w[0] == 510 && w[1] == 511 && b.clean());
}

// Tag for the GIF: IMAGE data of n quadwords
static Words gifTag(int n, bool eop = true) { return {(uint32_t)(n | (eop ? 0x8000 : 0)), 0x08000000, 0, 0}; }

static void directs()
{
    // Every way to cut the same stream in two has to give the same
    Words w = {unpack(V3 | B16, 3, 4), 0x00020001, 0x00040003, 0x00060005, 0x00080007, 9, code(0x50, 0, 5)};
    for (int n : {1, 2}) { Words t = gifTag(n); w.insert(w.end(), t.begin(), t.end()); for (int i = 0; i < n * 4; i++) w.push_back(100 * n + i); }
    w.insert(w.end(), {code(0x51, 0, 1), 0x8000, 0, 0, 0, code(0x30, 0, 0), 1, 2, 3, 4, code(0x14, 0, 3)});
    for (size_t cut = 0; cut <= w.size(); cut++) {
        Bench b;
        b.c.words(w.data(), cut);
        b.c.words(w.data() + cut, w.size() - cut);
        CHECK(b.is(4, 1, 2, 3, 4) && b.is(5, 4, 5, 6, 7) && b.is(6, 7, 8, 9, 0));
        CHECK(gifs.size() == 3 && gifs[0].size() == 32 && gifs[1].size() == 48 && gifs[2].size() == 16 && gifs[1][16] == 200);
        CHECK(b.c.directs == 2 && b.c.row[3] == 4 && (b.c.finish(), ran.size() == 1) && b.clean());
    }
    Bench b;
    for (uint32_t v : w) b.c.words(&v, 1);
    CHECK(gifs.size() == 3 && (b.c.finish(), ran.size() == 1) && b.clean());
    Words big = {code(0x50, 0, 0)}, t = gifTag(0x7FFF, false);      // 0 is 65536 quadwords
    for (int i = 0; i < 2; i++) { t[0] |= i << 15; big.insert(big.end(), t.begin(), t.end()); big.resize(big.size() + 0x7FFF * 4); }
    big.push_back(code(7, 0, 5));
    b.put(big);
    CHECK(gifs.size() == 5 && b.c.mark == 5 && b.clean());
    Words cutOff = {code(0x50, 0, 1), 0x8002, 0x08000000, 0, 0};    // promises two quadwords that are not there
    b.put(cutOff);
    CHECK(b.c.unknown.size() == 1);
}

static uint32_t tag(int id, int size) { return (uint32_t)id << 28 | size; }
enum { REFE, CNT, NEXT, REF, REFS, CALL, RET, END };

static void chains()
{
    const uint32_t mark = 0x07000000;
    Bench b;
    // A block that starts the program of its own number, so that the order shows
    auto step = [&](uint32_t v) { return Words{unpack(S | B32, 1, v), v, code(0x14, 0, v), 0}; };
    auto add = [&](Words &to, const Words &w) { to.insert(to.end(), w.begin(), w.end()); };
    Words m;
    add(m, {tag(CNT, 1), 0, code(4, 0, 0x55), 0}); add(m, step(1));                 // 0x1000
    add(m, {0x80000000 | tag(REF, 1), 0x2000, 0, 0});                               // 0x1020: with the interrupt bit
    add(m, {tag(REFS, 1), 0x80000010, 0, 0});                                       // 0x1030: from the scratchpad
    add(m, {tag(CALL, 1), 0x3000, 0, 0}); add(m, step(4));                          // 0x1040
    add(m, {tag(NEXT, 1), 0x5000, 0, 0}); add(m, step(9));                          // 0x1060
    b.blocks[0x1000] = m;
    b.blocks[0x2000] = step(2);
    b.blocks[0x80000000] = {9, 9, 9, 9}; add(b.blocks[0x80000000], step(3));
    m = {tag(CALL, 1), 0x4000, 0, 0}; add(m, step(5)); add(m, {tag(RET, 1), 0, 0, 0}); add(m, step(8));
    b.blocks[0x3000] = m;
    m = {tag(CNT, 1), 0, 0, 0}; add(m, step(6)); add(m, {tag(RET, 1), 0, 0, 0}); add(m, step(7));
    b.blocks[0x4000] = m;
    // The game's way to send a block: the codes in the REF tag, the data behind it, and a RET with data at the end
    m = {tag(REF, 2), 0x6000, code(4, 0, 0x66), unpack(V4 | B32, 2, 200)}; add(m, {tag(RET, 1), 0, mark | 1, mark | 2}); add(m, step(10));
    b.blocks[0x5000] = m;
    b.blocks[0x6000] = {1, 2, 3, 4, 5, 6, 7, 8};
    b.c.vif1(0x1000);
    CHECK(ran.size() == 10);
    for (size_t i = 0; i < ran.size(); i++) CHECK(ran[i].start == (int)i + 1);
    CHECK(ran.size() == 10 && ran[0].itop == 0x55 && ran[9].itop == 0x66 && b.is(200, 1, 2, 3, 4) && b.is(201, 5, 6, 7, 8) && b.c.mark == 2 && b.c.tags == 11 && b.clean());

    Bench e;                                // REFE and END, and no upper halves when tte is off
    e.blocks[0x100] = {tag(REFE, 1), 0x200, mark | 1, mark | 1, tag(CNT, 0), 0, 0, 0, tag(END, 1), 0, mark | 2, mark | 2, code(0x14, 0, 5), 0, 0, 0};
    e.blocks[0x200] = {code(0x14, 0, 4), 0, 0, 0};
    e.c.vif1(0x100, false);
    e.c.vif1(0x110, false);
    CHECK(ran.size() == 2 && ran[0].start == 4 && ran[1].start == 5 && e.c.mark == 0 && e.c.tags == 3 && e.clean());

    Bench g;                                // a picture for the GIF: its tag and its data are two blocks; the upper halves are not sent
    g.blocks[0x100] = {tag(CNT, 1), 0, 0xDEAD, 0xBEEF}; add(g.blocks[0x100], gifTag(2)); add(g.blocks[0x100], {tag(REFE, 2), 0x200, 0, 0});
    g.blocks[0x200] = {1, 2, 3, 4, 5, 6, 7, 8};
    g.c.gifChain(0x100);
    CHECK(gifs.size() == 1 && gifs[0].size() == 48 && gifs[0][16] == 1 && gifs[0][44] == 8 && g.clean());
}

static bool says(Bench &b, const char *what) { return b.c.unknown.size() == 1 && b.c.unknown[0] == what; }
static void mistakes()
{
    { Bench b; b.blocks[0x100] = {tag(NEXT, 0), 0x100, 0, 0}; b.c.vif1(0x100); CHECK(says(b, "DMA: a chain without an end at 0x100")); }
    { Bench b; b.blocks[0x100] = {tag(CALL, 0), 0x100, 0, 0}; b.c.vif1(0x100); CHECK(says(b, "DMA: a third CALL within two at 0x100") && b.c.tags == 2); }
    { Bench b; b.blocks[0x100] = {tag(REF, 1), 0x900, 0, 0}; b.c.vif1(0x100); CHECK(says(b, "DMA: no memory for the data at 0x900")); }
    { Bench b; b.c.vif1(0x100); CHECK(says(b, "DMA: no memory for a tag at 0x100")); }
    // The same list twice from two places is no endless chain
    { Bench b; b.blocks[0x100] = {tag(CALL, 0), 0x200, 0, 0, tag(CALL, 0), 0x200, 0, 0, tag(END, 0), 0, 0, 0}; b.blocks[0x200] = {tag(RET, 0), 0, code(0x14, 0, 1), 0};
      b.c.vif1(0x100); CHECK(ran.size() == 2 && b.clean()); }
    // Unknown codes: once each, with the place of the first, and what follows is still done
    { Bench b; b.blocks[0x100] = {tag(END, 1), 0, 0, 0, 0, code(0x08, 0, 0), code(0x08, 0, 1), code(0x14, 0, 6)}; b.c.vif1(0x100);
      CHECK(says(b, "VIF1: unknown code 0x08 at 0x114") && ran.size() == 1);
      b.put({code(0x08, 0, 0), code(0x63, 1, 0), code(0x67, 1, 0), code(0x6B, 1, 0)});
      CHECK(b.c.unknown.size() == 4 && b.c.unknown[1] == "VIF1: unknown code 0x63"); }
    { Bench b; b.blocks[0x100] = {tag(END, 0), 0, 0, code(0x20, 0, 0)}; b.c.vif1(0x100); CHECK(says(b, "VIF1: a chain ends within the data of code 0x20 at 0x100") && b.c.waiting.size() == 1);
      b.put({0x1234}); CHECK(b.c.mask == 0x1234 && b.c.waiting.empty()); }
}

// The same UNPACKs done a second time in another way: the data as a row of bits, the cycle and the address as counters that go on with every write.
// Every format, signed and unsigned, cycles of both kinds, masks, modes and FLG, with random data (the same in every run).
static uint32_t dice() { static uint32_t s = 1; s = s * 1664525 + 1013904223; return s >> 8; }
static void compared()
{
    const int formats[] = {S | B32, S | B16, S | B8, V2 | B32, V2 | B16, V2 | B8, V3 | B32, V3 | B16, V3 | B8, V4 | B32, V4 | B16, V4 | B8, V4 | B5};
    int wrong = 0;
    for (int test = 0; test < 13 * 400; test++) {
        Bench b;
        const int format = formats[test % 13], bits = format == (V4 | B5) ? 16 : 32 >> (format & 3), fields = format == (V4 | B5) ? 1 : (format >> 2) + 1;
        const int num = 1 + dice() % 40, cl = 1 + dice() % 6, wl = 1 + dice() % 6, mode = dice() % 3, address = dice() % 1024, tops = dice() % 1024;
        const bool isUnsigned = dice() & 1, flg = dice() & 1;
        const bool masked = cl < wl || (dice() & 1);
        uint32_t mask = 0, row[4], col[4], out[1024][4];
        for (int i = 0; i < 16; i++) { uint32_t m = dice() % 4; mask |= (m == 0 && i / 4 >= cl ? 1 : m) << i * 2; }     // a filled field without a value is not defined
        if (cl < wl && cl > 3) for (int i = 12; i < 16; i++) mask |= (mask >> i * 2 & 3 ? 0u : 1u) << i * 2;              // writes 4 and up share a mask: some of them are filled
        for (int f = 0; f < 4; f++) row[f] = dice() * 257, col[f] = dice() * 259;
        memset(out, 0xEE, sizeof out);
        b.c.tops = tops;
        b.put({code(5, 0, mode), code(0x20, 0, 0), mask, code(0x30, 0, 0), row[0], row[1], row[2], row[3], code(0x31, 0, 0), col[0], col[1], col[2], col[3], code(1, 0, wl << 8 | cl)});
        // how many elements are read: counted, not calculated
        int elements = 0;
        for (int i = 0, turn = 0; i < num; i++, turn = turn + 1 == wl ? 0 : turn + 1) elements += turn < cl;
        Words data((elements * fields * bits + 31) / 32);
        for (uint32_t &w : data) w = dice() ^ dice() << 16;
        auto take = [&](size_t bit, int n) { uint32_t v = 0; for (int i = 0; i < n; i++, bit++) if (bit / 32 < data.size()) v |= (data[bit / 32] >> bit % 32 & 1) << i; return v; };
        uint32_t now[4] = {};
        size_t bit = 0;
        for (int i = 0, turn = 0, to = address + (flg ? tops : 0); i < num; i++) {
            if (turn < cl) {
                for (int f = 0; f < 4; f++) {
                    if (format == (V4 | B5)) { now[f] = f < 3 ? take(bit + f * 5, 5) * 8 : take(bit + 15, 1) * 128; continue; }
                    const size_t from = bit + (fields == 1 ? 0 : fields == 2 ? f % 2 : f) * bits;
                    now[f] = from + bits > data.size() * 32 ? 0 : take(from, bits);
                    if (bits < 32 && !isUnsigned && now[f] >> (bits - 1)) now[f] -= 1u << bits;
                }
                bit += fields * bits;
            }
            for (int f = 0; f < 4; f++) {
                const int m = masked ? mask >> ((turn > 3 ? 3 : turn) * 4 + f) * 2 & 3 : 0;
                uint32_t v = now[f];
                if (m == 3) continue;
                if (m == 0 && mode && format != (V4 | B5)) { v += row[f]; if (mode == 2) row[f] = v; }
                out[to % 1024][f] = m == 1 ? row[f] : m == 2 ? col[turn > 3 ? 3 : turn] : v;
            }
            to++;
            if (++turn == wl) { turn = 0; if (cl > wl) to += cl - wl; }
        }
        Words w = {unpack(format | (masked ? MASKED : 0), num, address | (flg ? FLG : 0) | (isUnsigned ? USN : 0))};
        w.insert(w.end(), data.begin(), data.end());
        w.push_back(code(7, 0, 0x77));                          // comes at the right place only if the size was right
        b.put(w);
        if (memcmp(out, b.vu.data, sizeof out) || memcmp(row, b.c.row, sizeof row) || b.c.mark != 0x77 || !b.c.waiting.empty() || !b.c.unknown.empty()) {
            if (!wrong++) printf("unpack %02X num %d cl %d wl %d mode %d mask %d %08X unsigned %d: differs\n", format, num, cl, wl, mode, masked, mask, isUnsigned);
        }
    }
    CHECK(wrong == 0);
}

// What the lists of the game look like: a frame of the original has these codes and packets, here with made-up numbers
static void asTheGame()
{
    Bench b;
    // One tag for the registers and one for the vertices of a text, without EOP and with it, both in one DIRECT
    b.put({code(0x50, 0, 6), 1, 0x10000000, 0xE, 0, 0xAA, 0, 0x42, 0, 0x8003, 0x24000000, 0x53, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, code(0x07, 0, 1)});
    CHECK(b.c.mark == 1 && b.c.directs == 1 && gifs.size() == 2 && gifs[1][0] == 3 && gifs[1].size() == 64 && b.clean());
    // A mesh: places, texels and colours of a vertex lie side by side, CL quadwords apart, in the buffer that TOPS gives; the row moves the places
    b.put({code(3, 0, 0x120), code(2, 0, 0x190), code(0x30, 0, 0), 1000, 2000, 3000, 0, code(1, 0, 0x0103), code(5, 0, 1)});
    b.put({unpack(V3 | B16, 2, FLG | 1), 0xFFFE0001, 0x00040003, 0x00060005, code(5, 0, 0)});
    b.put({unpack(V2 | B16, 2, FLG | USN | 2), 0x8000FFFF, 0x00020001, unpack(V3 | B8, 2, FLG | USN | 3), 0x04FF0201, 0x00000605, code(1, 0, 0x0101), code(0x14, 0, 0x55)});
    CHECK(b.is(0x121, 1001, 1998, 3003, 4) && b.is(0x124, 1004, 2005, 3006, 0));
    CHECK(b.is(0x122, 0xFFFF, 0x8000, 0xFFFF, 0x8000) && b.is(0x125, 1, 2, 1, 2) && b.is(0x123, 1, 2, 255, 4) && b.is(0x126, 4, 5, 6, 0));
    CHECK((b.c.finish(), ran.size() == 1) && ran[0].top == 0x120 && b.c.tops == 0x2B0 && b.untouched(0x120) && b.untouched(0x127) && b.clean());
    // The data behind a program's start still reaches it: the program runs when the next one is started, or at a FLUSH
    ran.clear();
    b.put({code(0x14, 0, 1), unpack(S | B32, 1, 0), 77, code(0x14, 0, 2), unpack(S | B32, 1, 0), 78});
    CHECK(ran.size() == 1 && ran[0].start == 1 && ran[0].first == 77);
    b.put({code(0x11, 0, 0), unpack(S | B32, 1, 0), 79});
    CHECK(ran.size() == 2 && ran[1].start == 2 && ran[1].first == 78 && b.clean());
    // TOPS runs round the memory's end as well
    b.put({code(3, 0, 0x300), code(2, 0, 0x200), code(0x14, 0, 0), unpack(S | B32, 1, FLG | 0x3FF), 5});
    CHECK(b.c.tops == 0x100 && b.at(0x0FF, 0) == 5 && b.clean());
}

int main()
{
    formats();
    cyclesAndMasks();
    programs();
    directs();
    chains();
    mistakes();
    compared();
    asTheGame();
    printf("%d checks, %d wrong\n", checks, bad);
    return bad != 0;
}
