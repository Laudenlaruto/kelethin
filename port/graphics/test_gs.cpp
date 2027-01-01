// Checks gs.cpp: the arrangement of the memory, transfers, and small drawings whose result is known. No data of the game is needed.
//   clang++ -std=c++20 -O2 -Wall -I. port/graphics/gs.cpp port/graphics/test_gs.cpp -lz -o build/port/test_gs && build/port/test_gs [picture.png]
#include "ps2draw.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <set>

using ps2::Gs;
typedef std::vector<uint8_t> Bytes;
static int checks, failures, dummy;
#define CHECK(what, ...) do { checks++; if (!(what)) { failures++; printf("line %d: %s", __LINE__, #what); printf(" | " __VA_ARGS__); printf("\n"); } } while (0)

struct Kind { const char *name; int psm, bits, wide, high; };       // the page's size in pixels
static const Kind kinds[] = {{"CT32", 0, 32, 64, 32}, {"CT24", 1, 24, 64, 32}, {"CT16", 2, 16, 64, 64}, {"CT16S", 0x0A, 16, 64, 64}, {"T8", 0x13, 8, 128, 64}, {"T4", 0x14, 4, 128, 128},
                             {"T8H", 0x1B, 8, 64, 32}, {"T4HL", 0x24, 4, 64, 32}, {"T4HH", 0x2C, 4, 64, 32}, {"Z32", 0x30, 32, 64, 32}, {"Z24", 0x31, 24, 64, 32}, {"Z16", 0x32, 16, 64, 64},
                             {"Z16S", 0x3A, 16, 64, 64}};

static uint64_t tex0(int block, int width, int psm, int tw, int th, int tcc, int tfx, int palette = 0, int cpsm = 0, int csm = 0, int csa = 0, int cld = 0)
{
    return uint64_t(block) | uint64_t(width) << 14 | uint64_t(psm) << 20 | uint64_t(tw) << 26 | uint64_t(th) << 30 | uint64_t(tcc) << 34 | uint64_t(tfx) << 35 | uint64_t(palette) << 37 |
           uint64_t(cpsm) << 51 | uint64_t(csm) << 55 | uint64_t(csa) << 56 | uint64_t(cld) << 61;
}
static void begin(Gs &g, int block, int width, int psm, int x, int y, int w, int h)
{
    g.write(0x50, uint64_t(block) << 32 | uint64_t(width) << 48 | uint64_t(psm) << 56);
    g.write(0x51, uint64_t(x) << 32 | uint64_t(y) << 48);
    g.write(0x52, uint64_t(w) | uint64_t(h) << 32);
    g.write(0x53, 0);
}
static uint32_t word(const Gs &g, uint32_t at) { uint32_t w; memcpy(&w, &g.memory[at], 4); return w; }

// Where the bits of one pixel are, found by writing it: the number of the first bit in the memory, and how many are set
static std::pair<long, int> find(const Kind &k, int x, int y)
{
    static Gs g;
    static const uint8_t ones[16] = {255, 255, 255, 255}, none[16] = {};
    begin(g, 0, 2, k.psm, x, y, 1, 1); g.image(ones, 16);
    long first = -1; int count = 0;
    for (uint32_t w = 0; w < 2048; w++)
        if (uint32_t v = word(g, w * 4)) { if (first < 0) first = long(w) * 32 + __builtin_ctz(v); count += __builtin_popcount(v); }
    begin(g, 0, 2, k.psm, x, y, 1, 1); g.image(none, 16);
    return {first, count};
}

static void arrangement()
{
    for (const Kind &k : kinds) {                       // every pixel of a page has a place of its own inside the page
        std::set<long> places;
        bool right = true;
        for (int y = 0; y < k.high; y++)
            for (int x = 0; x < k.wide; x++) {
                auto [at, count] = find(k, x, y);
                right = right && count == k.bits && at >= 0;
                places.insert(at);
            }
        CHECK(right && places.size() == size_t(k.wide * k.high), "%s: %zu places", k.name, places.size());
    }
    // The known order, written out as numbers and not as the rules of gs.cpp. Blocks of 256 bytes first
    auto blocks = [](const Kind &k, int bw, int bh, const std::vector<int> &want) {
        for (size_t i = 0; i < want.size(); i++) {
            int across = k.wide / bw, x = int(i) % across * bw, y = int(i) / across * bh;
            long got = find(k, x, y).first / 2048;
            CHECK(got == want[i], "%s: block at %d,%d is %ld, not %d", k.name, x, y, got, want[i]);
        }
    };
    const std::vector<int> b32 = {0, 1, 4, 5, 16, 17, 20, 21, 2, 3, 6, 7, 18, 19, 22, 23, 8, 9, 12, 13, 24, 25, 28, 29, 10, 11, 14, 15, 26, 27, 30, 31};
    const std::vector<int> b16 = {0, 2, 8, 10, 1, 3, 9, 11, 4, 6, 12, 14, 5, 7, 13, 15, 16, 18, 24, 26, 17, 19, 25, 27, 20, 22, 28, 30, 21, 23, 29, 31};
    const std::vector<int> b16s = {0, 2, 16, 18, 1, 3, 17, 19, 8, 10, 24, 26, 9, 11, 25, 27, 4, 6, 20, 22, 5, 7, 21, 23, 12, 14, 28, 30, 13, 15, 29, 31};
    const std::vector<int> z32 = {24, 25, 28, 29, 8, 9, 12, 13, 26, 27, 30, 31, 10, 11, 14, 15, 16, 17, 20, 21, 0, 1, 4, 5, 18, 19, 22, 23, 2, 3, 6, 7};
    const std::vector<int> z16 = {24, 26, 16, 18, 25, 27, 17, 19, 28, 30, 20, 22, 29, 31, 21, 23, 8, 10, 0, 2, 9, 11, 1, 3, 12, 14, 4, 6, 13, 15, 5, 7};
    const std::vector<int> z16s = {24, 26, 8, 10, 25, 27, 9, 11, 16, 18, 0, 2, 17, 19, 1, 3, 28, 30, 12, 14, 29, 31, 13, 15, 20, 22, 4, 6, 21, 23, 5, 7};
    blocks(kinds[11], 16, 8, z16); blocks(kinds[12], 16, 8, z16s);
    blocks(kinds[0], 8, 8, b32); blocks(kinds[4], 16, 16, b32); blocks(kinds[2], 16, 8, b16); blocks(kinds[5], 32, 16, b16); blocks(kinds[3], 16, 8, b16s); blocks(kinds[9], 8, 8, z32);
    // then the pixels of a column
    auto row = [](const Kind &k, int y, const std::vector<int> &want) {
        for (int x = 0; x < int(want.size()); x++) {
            long got = find(k, x, y).first / k.bits;
            CHECK(got == want[size_t(x)], "%s: pixel %d,%d is %ld, not %d", k.name, x, y, got, want[size_t(x)]);
        }
    };
    row(kinds[0], 0, {0, 1, 4, 5, 8, 9, 12, 13}); row(kinds[0], 1, {2, 3, 6, 7, 10, 11, 14, 15}); row(kinds[0], 2, {16, 17, 20, 21});
    row(kinds[2], 0, {0, 2, 8, 10, 16, 18, 24, 26, 1, 3, 9, 11, 17, 19, 25, 27}); row(kinds[2], 1, {4, 6, 12, 14, 20, 22, 28, 30, 5, 7, 13, 15, 21, 23, 29, 31});
    row(kinds[4], 0, {0, 4, 16, 20, 32, 36, 48, 52, 2, 6, 18, 22, 34, 38, 50, 54}); row(kinds[4], 1, {8, 12, 24, 28, 40, 44, 56, 60, 10, 14, 26, 30, 42, 46, 58, 62});
    row(kinds[4], 2, {33, 37, 49, 53, 1, 5, 17, 21, 35, 39, 51, 55, 3, 7, 19, 23}); row(kinds[4], 4, {96, 100, 112, 116, 64, 68, 80, 84, 98, 102, 114, 118, 66, 70, 82, 86});
    row(kinds[4], 6, {65, 69, 81, 85, 97, 101, 113, 117, 67, 71, 83, 87, 99, 103, 115, 119});
    row(kinds[5], 0, {0, 8, 32, 40, 64, 72, 96, 104, 2, 10, 34, 42, 66, 74, 98, 106, 4, 12, 36, 44}); row(kinds[5], 2, {65, 73, 97, 105, 1, 9, 33, 41, 67, 75});
    // The parts of a word: CT24 below, T8H above, T4HL and T4HH its two halves
    for (int i = 0; i < 40; i++) {
        int x = i * 7 % 64, y = i * 5 % 32;
        long w = find(kinds[0], x, y).first;
        CHECK(find(kinds[1], x, y).first == w && find(kinds[6], x, y).first == w + 24 && find(kinds[7], x, y).first == w + 24 && find(kinds[8], x, y).first == w + 28);
    }
}

// A picture of random colours in every format: read back through texture(), with a palette where the format has one, once sent whole and once in odd pieces
static void transfers()
{
    for (const Kind &k : kinds)
        for (int pieces = 0; pieces < 2; pieces++) {
            Gs g;
            uint32_t seed = 12345;
            auto random = [&] { seed = seed * 1664525 + 1013904223; return uint8_t(seed >> 24); };
            const int w = 256, h = 128, block = 160 + 3;            // not at the beginning of a page
            Bytes palette(1024), data(size_t(w * h * k.bits / 8 + 15) & ~15ull);
            for (auto &b : palette) b = random();
            for (auto &b : data) b = random();
            std::fill(g.memory.begin(), g.memory.end(), 0x5A);
            int entries = k.bits == 8 ? 256 : 16, across = k.bits == 8 ? 16 : 8;
            begin(g, 8000, 1, 0, 0, 0, across, entries / across); g.image(palette.data(), size_t(entries) * 4);
            begin(g, block, 4, k.psm, 0, 0, w, h);
            if (!pieces) g.image(data.data(), data.size());
            else for (size_t at = 0, n = 1; at < data.size(); at += n, n = n * 5 % 37 + 1) { n = std::min(n, data.size() - at); g.image(&data[at], n); }
            int tw, th, wrong = 0;
            Bytes out = g.texture(tex0(block, 4, k.psm, 8, 7, 1, 0, 8000, 0), 0x40 | 0x80ull << 32, tw, th);
            Bytes part = g.texture(tex0(block, 4, k.psm, 8, 7, 1, 0, 8000, 0), 0x40 | 0x80ull << 32, tw, th, 50, 30);
            bool same = part.size() == 50 * 30 * 4 && tw == 256 && th == 128;
            for (size_t y = 0; same && y < 30; y++) same = !memcmp(&part[y * 200], &out[y * 1024], 200);
            CHECK(same, "%s: a part of it", k.name);
            CHECK(tw == w && th == h);
            for (int i = 0; i < w * h; i++) {
                uint32_t v = 0, want;
                if (k.bits == 4) v = data[size_t(i / 2)] >> (i & 1) * 4 & 15;
                else memcpy(&v, &data[size_t(i * k.bits / 8)], size_t(k.bits / 8));
                if (k.bits <= 8) {
                    uint32_t e = k.bits == 8 ? (v & 0xE7) | (v & 8) << 1 | (v & 16) >> 1 : v;     // CSM1 changes places 8 to 15 and 16 to 23
                    memcpy(&want, &palette[e * 4], 4);
                } else if (k.bits == 16) want = (v & 31) << 3 | (v >> 5 & 31) << 11 | (v >> 10 & 31) << 19 | (v >> 15 ? 0x80000000 : 0x40000000);
                else want = k.bits == 24 ? v | 0x40000000 : v;
                wrong += memcmp(&want, &out[size_t(i) * 4], 4) != 0;
            }
            CHECK(!wrong, "%s, pieces %d: %d pixels", k.name, pieces, wrong);
            CHECK(g.uploads == 2 && g.unknown.empty());
            if (k.bits == 24 || k.psm == 0x1B) {                    // the rest of the word is as it was
                uint32_t keep = k.bits == 24 ? 0xFF000000 : 0x00FFFFFF;
                CHECK((word(g, uint32_t(block) * 256) & keep) == (0x5A5A5A5A & keep), "%s", k.name);
            }
            // Local to local, to another place
            g.write(0x50, uint64_t(block) | 4ull << 16 | uint64_t(k.psm) << 24 | uint64_t(4096) << 32 | 4ull << 48 | uint64_t(k.psm) << 56);
            g.write(0x51, 0); g.write(0x52, w | uint64_t(h) << 32); g.write(0x53, 2);
            CHECK(g.texture(tex0(4096, 4, k.psm, 8, 7, 1, 0, 8000, 0), 0x40 | 0x80ull << 32, tw, th) == out, "%s copied", k.name);
        }
}

struct Canvas : Gs {                                    // CT32 at page 0, depth at page 160
    int width, height;
    Canvas(int w = 64, int h = 64, int psm = 0, int zpsm = 0) : width(w), height(h)
    {
        write(0x1A, 1); write(0x46, 1);
        write(0x4C, uint64_t((w + 63) / 64) << 16 | uint64_t(psm) << 24); write(0x4E, 160 | uint64_t(zpsm) << 24);
        write(0x40, uint64_t(w - 1) << 16 | uint64_t(h - 1) << 48);
        write(0x18, 0x8000 | 0x8000ull << 32);          // the frame's corner is at 2048, 2048
        write(0x47, 0x30000);                           // depth test: always
    }
    void colour(int r, int g, int b, int a = 128) { write(1, uint64_t(r | g << 8 | b << 16) | uint64_t(a) << 24 | 0x3F800000ull << 32); }
    void at(float x, float y, uint32_t z = 0) { write(5, uint64_t(0x8000 + int(x * 16)) | uint64_t(0x8000 + int(y * 16)) << 16 | uint64_t(z) << 32); }
    void uv(float u, float v) { write(3, uint64_t(u * 16) | uint64_t(v * 16) << 16); }
    void box(float x, float y, float x1, float y1, uint32_t z = 0) { at(x, y); at(x1, y1, z); }
    uint32_t pixel(int x, int y, int fbp = 0) const { int w, h; Bytes t = texture(tex0(fbp * 32, (width + 63) / 64, int(reg[0x4C] >> 24 & 63), 10, 10, 1, 0), 0x8000000000ull, w, h);
                                                      uint32_t v; memcpy(&v, &t[size_t(y * w + x) * 4], 4); return v; }
};

static void drawing()
{
    {   // Two triangles make a rectangle: every pixel once, none twice, the right and lower edge left out
        for (int turn = 0; turn < 2; turn++) {
            Canvas c;
            c.write(0x42, 2 << 2 | 2 << 4 | 1 << 6 | 128ull << 32);     // (source - 0) * 1.0 + what is there
            c.write(0, 3 | 1 << 6); c.colour(10, 0, 0);
            float p[4][2] = {{8, 8}, {40, 8}, {8, 24}, {40, 24}};
            int order[2][6] = {{0, 1, 2, 1, 2, 3}, {0, 1, 3, 3, 2, 0}};
            for (int i : order[turn]) c.at(p[i][0], p[i][1]);
            int wrong = 0;
            Bytes o = c.picture(0, 1, 0, 64, 64);
            for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) wrong += o[size_t(y * 64 + x) * 4] != (x >= 8 && x < 40 && y >= 8 && y < 24 ? 10 : 0);
            CHECK(!wrong, "%d pixels", wrong);
            CHECK(c.triangles == 2);
        }
    }
    {   // A fan around a point that lies between the pixels, additive: no hole and no pixel twice inside
        Canvas c;
        c.write(0x42, 2 << 2 | 2 << 4 | 1 << 6 | 128ull << 32); c.write(0, 5 | 1 << 6); c.colour(7, 0, 0);
        const float ring[][2] = {{3.3f, 5.1f}, {30.7f, 2.2f}, {60.1f, 9.9f}, {55.5f, 40.4f}, {33.2f, 61.7f}, {6.6f, 50.3f}, {3.3f, 5.1f}};
        c.at(31.4f, 29.9f);
        for (auto &p : ring) c.at(p[0], p[1]);
        Bytes o = c.picture(0, 1, 0, 64, 64);
        int twice = 0;
        for (int i = 0; i < 4096; i++) twice += o[size_t(i) * 4] != 0 && o[size_t(i) * 4] != 7;
        CHECK(!twice && c.triangles == 6);
        for (int y = 12; y < 38; y++) for (int x = 10; x < 52; x++) if (o[size_t(y * 64 + x) * 4] != 7) { CHECK(false, "hole at %d,%d", x, y); }
    }
    {   // Gouraud: exact at the corners, half between; flat: the last vertex
        Canvas c;
        c.write(0, 3 | 1 << 3);
        c.colour(255, 0, 0); c.at(0, 0); c.colour(0, 255, 0); c.at(51, 0); c.colour(0, 0, 255); c.at(0, 51);
        CHECK(c.pixel(0, 0) == 0x800000FF, "%08X", c.pixel(0, 0));
        CHECK(c.pixel(10, 20) == (0x80000000u | 105 | 50 << 8 | 100 << 16), "%08X", c.pixel(10, 20));       // 5 a pixel
        CHECK(c.pixel(51, 0) == 0 && c.pixel(50, 0) == (0x80000000u | 5 | 250 << 8), "%08X", c.pixel(50, 0));
        c.write(0, 3);
        c.colour(255, 0, 0); c.at(0, 0); c.colour(0, 255, 0); c.at(51, 0); c.colour(1, 2, 3); c.at(0, 51);
        CHECK(c.pixel(10, 20) == 0x80030201);
    }
    {   // A picture drawn as a sprite, pixel for pixel, with UV and with ST; then twice as large and bilinear
        Canvas c;
        Bytes t(32 * 32 * 4);
        for (int i = 0; i < 32 * 32; i++) { t[size_t(i) * 4] = uint8_t(i % 32 * 8); t[size_t(i) * 4 + 1] = uint8_t(i / 32 * 8); t[size_t(i) * 4 + 2] = 77; t[size_t(i) * 4 + 3] = 128; }
        begin(c, 8192, 1, 0, 0, 0, 32, 32); c.image(t.data(), t.size());
        c.write(6, tex0(8192, 1, 0, 5, 5, 1, 0)); c.write(8, 5);
        auto same = [&](int x0, int y0) { int n = 0; Bytes o = c.picture(0, 1, 0, 64, 64);
            for (int y = 0; y < 32; y++) for (int x = 0; x < 32; x++) n += memcmp(&o[size_t((y + y0) * 64 + x + x0) * 4], &t[size_t(y * 32 + x) * 4], 3) != 0; return n; };
        c.colour(128, 128, 128);
        c.write(0, 6 | 1 << 4 | 1 << 8); c.uv(0, 0); c.at(5, 6); c.uv(32, 32); c.at(37, 38);
        CHECK(same(5, 6) == 0);
        auto st = [&](float s, float t0) { uint32_t a, b; memcpy(&a, &s, 4); memcpy(&b, &t0, 4); c.write(2, a | uint64_t(b) << 32); };
        c.write(0, 6 | 1 << 4); st(0, 0); c.at(20, 20); st(1, 1); c.at(52, 52);
        CHECK(same(20, 20) == 0);
        c.write(0x14, 1 << 5); c.write(0, 6 | 1 << 4 | 1 << 8); c.uv(0, 0); c.at(0, 0); c.uv(32, 32); c.at(64, 64);
        CHECK((c.pixel(20, 11) & 255) == 76 && (c.pixel(21, 11) & 255) == 80, "%08X", c.pixel(20, 11));      // u = 10: half of 72 and 80; u = 10.5: 80
        // Modulate: 0x40 is one half; highlight adds the alpha
        c.write(0x14, 0); c.write(0, 6 | 1 << 4 | 1 << 8); c.colour(64, 255, 128, 32); c.uv(0, 0); c.at(0, 0); c.uv(32, 32); c.at(32, 32);
        CHECK(c.pixel(16, 24) == (uint32_t(64) | 255 << 8 | 77 << 16 | 32u << 24), "%08X", c.pixel(16, 24));
        c.write(6, tex0(8192, 1, 0, 5, 5, 1, 2)); c.uv(0, 0); c.at(0, 0); c.uv(32, 32); c.at(32, 32);
        CHECK(c.pixel(16, 24) == (uint32_t(96) | 255 << 8 | 109 << 16 | 160u << 24), "%08X", c.pixel(16, 24));
        // Region repeat: texels 8 to 15 only
        c.write(6, tex0(8192, 1, 0, 5, 5, 1, 1)); c.write(8, 3 | 7 << 4 | 8 << 14 | 1 << 2); c.uv(0, 0); c.at(0, 0); c.uv(32, 32); c.at(32, 32);
        CHECK((c.pixel(3, 0) & 255) == 88 && (c.pixel(19, 0) & 255) == 88);
    }
    {   // Perspective: 1/q goes from 1 to 4 over the edge, so in the middle of the screen s/q is a fifth of the way
        Canvas c;
        Bytes t(256 * 4);
        for (int i = 0; i < 256; i++) t[size_t(i) * 4] = uint8_t(i);
        begin(c, 8192, 4, 0, 0, 0, 256, 1); c.image(t.data(), t.size());
        c.write(6, tex0(8192, 4, 0, 8, 0, 1, 1)); c.write(0, 4 | 1 << 4);
        auto v = [&](float s, float q, float x, float y) {
            uint32_t a, b; float sq = s * q; memcpy(&a, &sq, 4); memcpy(&b, &q, 4);
            c.write(1, 0x80808080u | uint64_t(b) << 32); c.write(2, a); c.at(x, y); };
        v(0, 1, 0, 0); v(0, 1, 0, 40); v(1, 0.25f, 40, 0); v(1, 0.25f, 40, 40);
        CHECK((c.pixel(20, 20) & 255) == 51, "%d", c.pixel(20, 20) & 255);
    }
    {   // Blending 0x44: source and destination by the source's alpha
        Canvas c;
        c.write(0, 6); c.colour(200, 100, 0); c.box(0, 0, 64, 64);
        c.write(0x42, 0x44); c.write(0, 6 | 1 << 6); c.colour(0, 200, 255, 64); c.box(10, 10, 20, 20);
        CHECK(c.pixel(15, 15) == (100u | 150 << 8 | 127 << 16 | 64u << 24), "%08X", c.pixel(15, 15));
        CHECK(c.pixel(20, 15) == 0x800064C8 && c.pixel(10, 10) == c.pixel(19, 19));
        c.write(0x49, 1); c.box(30, 30, 40, 40);        // PABE: alpha below 0x80 is not blended
        CHECK(c.pixel(35, 35) == 0x40FFC800, "%08X", c.pixel(35, 35));
        c.write(0x49, 0); c.write(0x42, 2 << 2 | 2 << 4 | 1 << 6 | 128ull << 32); c.write(0x4A, 1); c.box(50, 50, 60, 60);
        CHECK(c.pixel(55, 55) == (200u | 255 << 8 | 255 << 16 | 0xC0u << 24), "%08X", c.pixel(55, 55));
        c.write(0x46, 0); c.box(50, 50, 60, 60);        // without COLCLAMP the sum goes around
        CHECK((c.pixel(55, 55) >> 8 & 255) == ((255 + 200) & 255) && (c.pixel(55, 55) >> 16 & 255) == 254);
    }
    for (int zpsm : {0, 1, 2, 10}) {                    // Depth: greater or equal is in front
        Canvas c(64, 64, 0, zpsm);
        c.write(0x47, 0x50000); c.write(0, 6);
        c.colour(1, 0, 0); c.box(0, 0, 40, 40, 1000); c.colour(2, 0, 0); c.box(20, 0, 60, 40, 999); c.colour(3, 0, 0); c.box(0, 20, 10, 40, 1000);
        CHECK((c.pixel(30, 10) & 255) == 1 && (c.pixel(50, 10) & 255) == 2 && (c.pixel(5, 30) & 255) == 3, "z format %d", zpsm);
        c.write(0x47, 0x70000); c.colour(4, 0, 0); c.box(0, 0, 5, 5, 1000);
        CHECK((c.pixel(2, 2) & 255) == 1);
        c.write(0x4E, 160 | uint64_t(zpsm) << 24 | 1ull << 32); c.box(0, 0, 5, 5, 2000); c.write(0x47, 0x50000); c.colour(5, 0, 0); c.box(0, 0, 5, 5, 1500);    // ZMSK: 2000 was not kept
        CHECK((c.pixel(2, 2) & 255) == 5);
    }
    {   // Alpha test: at least 0x60 passes; what happens to the others
        for (int fail = 0; fail < 4; fail++) {
            Canvas c;
            c.write(0, 6); c.colour(9, 9, 9, 1); c.box(0, 0, 64, 64, 5);
            c.write(0x47, 0x50000 | 1 | 5 << 1 | 0x60 << 4 | uint64_t(fail) << 12);
            c.colour(50, 0, 0, 0x60); c.box(0, 0, 10, 10, 7); c.colour(60, 0, 0, 0x5F); c.box(20, 0, 30, 10, 7);
            CHECK(c.pixel(5, 5) == 0x60000032);
            uint32_t want[4] = {0x01090909, 0x5F00003C, 0x01090909, 0x0100003C};
            CHECK(c.pixel(25, 5) == want[fail], "AFAIL %d: %08X", fail, c.pixel(25, 5));
            c.write(0x47, 0x50000); c.colour(70, 0, 0); c.box(0, 0, 64, 10, 6);
            CHECK((c.pixel(25, 5) & 255) == (fail == 2 ? 9u : 70u) && (c.pixel(5, 5) & 255) == 50);
        }
    }
    {   // Destination alpha, FBMSK, fog, scissor, a frame buffer of 16 bits, ADC and PRMODE through a GIF packet
        Canvas c;
        c.write(0, 6); c.colour(1, 1, 1, 0x80); c.box(0, 0, 32, 64); c.colour(1, 1, 1, 0x7F); c.box(32, 0, 64, 64);
        c.write(0x47, 0x30000 | 1 << 14 | 1 << 15); c.colour(2, 2, 2, 0x80); c.box(0, 0, 64, 10);
        CHECK(c.pixel(5, 5) == 0x80020202 && c.pixel(40, 5) == 0x7F010101);
        c.write(0x47, 0x30000); c.write(0x4C, 1ull << 16 | 0xFF00FF00ull << 32); c.colour(0x33, 0x44, 0x55, 0); c.box(0, 20, 64, 30);
        CHECK(c.pixel(5, 25) == 0x80550133);
        c.write(0x4C, 1 << 16); c.write(0x3D, 200); c.write(0, 6 | 1 << 5); c.colour(0, 0, 0); c.write(0x0A, 0x80ull << 56); c.box(0, 40, 10, 50);
        CHECK((c.pixel(5, 45) & 255) == 100, "%08X", c.pixel(5, 45));
        c.write(0x40, 10 | 12ull << 16 | 10ull << 32 | 12ull << 48); c.write(0, 6); c.colour(99, 0, 0); c.box(-20, -20, 64, 64);
        CHECK((c.pixel(10, 10) & 255) == 99 && (c.pixel(12, 12) & 255) == 99 && (c.pixel(13, 12) & 255) != 99 && (c.pixel(9, 12) & 255) != 99);

        Canvas d(64, 64, 2);
        d.write(0, 6); d.colour(0xFF, 0x47, 0x08, 0x80); d.box(0, 0, 9, 9);
        CHECK(d.pixel(3, 3) == 0x800840F8, "%08X", d.pixel(3, 3));

        d.write(0x44, 7 | 4 << 4 | 3 << 8); d.write(0x45, 1); d.colour(0x40, 0x40, 0x40, 0); d.box(0, 0, 8, 8);     // dithering in the first row: -1, -4, 3, 0
        CHECK((d.pixel(0, 0) & 255) == 0x38 && (d.pixel(5, 0) & 255) == 0x38 && (d.pixel(2, 4) & 255) == 0x40 && (d.pixel(3, 0) & 255) == 0x40 && (d.pixel(0, 1) & 255) == 0x40);

        Canvas e;
        e.write(0x1A, 0); e.write(0x1B, 1 << 3);        // the attributes come from PRMODE: gouraud, although PRIM says flat
        uint32_t at = 0x8000, p[] = {uint32_t(4 | 1 << 15), 1u << 14 | 4u << 15 | 2u << 28, 0x51, 0,   100, 0, 0, 128,  at, at, 0, 0,
                                     200, 0, 0, 128,  at + 640, at, 0, 0,
                                     100, 0, 0, 128,  at, at + 640, 0, 1 << 15,   200, 0, 0, 128,  at + 640, at + 640, 0, 0,  0xDEAD, 0, 0, 0};
        size_t used = e.gif(reinterpret_cast<uint8_t *>(p), sizeof p / 16);
        CHECK(used == 9 && e.triangles == 1 && (e.pixel(30, 30) & 255) == 175 && e.pixel(5, 5) == 0, "%zu quadwords, %ld triangles, %08X", used, e.triangles, e.pixel(30, 30));
        // REGLIST with three registers (filled up to two quadwords), then IMAGE
        uint64_t q[] = {1 | 1ull << 58 | 3ull << 60, 0x551, 0x3F80000080000021, at | uint64_t(at) << 16, (at + 160) | uint64_t(at + 160) << 16, 0,
                      1 | 1 << 15 | 2ull << 58, 0, 0x1111111122222222, 0x3333333344444444};
        e.write(0, 6); begin(e, 8192, 1, 0, 0, 0, 2, 2);
        used = e.gif(reinterpret_cast<uint8_t *>(q), sizeof q / 16);
        CHECK(used == 5 && e.sprites == 1 && e.pixel(9, 9) == 0x80000021 && word(e, 8192 * 256) == 0x22222222 && word(e, 8192 * 256 + 12) == 0x33333333, "%zu", used);
        CHECK(e.unknown.empty(), "%s", e.unknown[0].c_str());
    }
    {   // Context 2, set up and drawn by one GIF packet the way the game does it: A+D, then ST, RGBAQ, XYZF2 with texture and fog
        Canvas c;
        std::vector<uint64_t> p;
        uint32_t t[64];
        for (uint32_t i = 0; i < 64; i++) t[i] = 0x80000000 | i * 2;
        begin(c, 8192, 1, 0, 0, 0, 64, 1); c.image(reinterpret_cast<uint8_t *>(t), 256);
        auto set = [&](int r, uint64_t v) { p.push_back(v); p.push_back(uint64_t(r)); };
        p.push_back(8 | 1ull << 60); p.push_back(0xE);
        set(0x4D, 100 | 1 << 16); set(0x4F, 130 | 1 << 24); set(0x41, 63 << 16 | 63ull << 48); set(0x19, 0x7000 | 0x7000ull << 32); set(0x48, 0x50000);
        set(0x07, tex0(8192, 1, 0, 6, 0, 1, 1)); set(0x3D, 0x40 << 8); set(0x15, 0);
        p.push_back(4 | 1 << 15 | 1ull << 46 | uint64_t(4 | 1 << 4 | 1 << 5 | 1 << 9) << 47 | 3ull << 60); p.push_back(0x412);
        for (int i = 0; i < 4; i++) {                   // s / q goes from 0 to 1 over 32 pixels, with 1/q from 1 to 2; the depth is 0x123456
            float s = i & 1 ? 0.5f : 0, q = i & 1 ? 0.5f : 1;
            uint32_t a, b; memcpy(&a, &s, 4); memcpy(&b, &q, 4);
            p.push_back(a); p.push_back(b);
            p.push_back(0x80ull << 32 | 0x80); p.push_back(0x80ull << 32 | 0x80);
            p.push_back(uint64_t(0x7000 + (i & 1) * 512) | uint64_t(0x7000 + (i >> 1) * 512) << 32); p.push_back(0x123456ull << 4 | 0x80ull << 36);
        }
        size_t used = c.gif(reinterpret_cast<uint8_t *>(p.data()), p.size() / 2);
        int w, h;
        uint32_t depth; memcpy(&depth, &c.texture(tex0(130 * 32, 1, 0x31, 6, 6, 1, 0), 0, w, h)[(16 * 64 + 16) * 4], 4);
        // In the middle s/q = 1/3, texel 21, colour 42; half of it with half of the fog's green
        CHECK(used == p.size() / 2 && c.pixel(16, 16, 100) == 0x80002015 && depth == 0x123456, "%zu quadwords, %08X, depth %06X", used, c.pixel(16, 16, 100), depth);
        CHECK(c.pixel(16, 16) == 0 && c.pixel(40, 16, 100) == 0 && c.triangles == 2 && c.unknown.empty());
    }
    {   // 8 bits with a row of a 16-bit picture as the palette (CSM2), TEXA with AEM, region clamp, HIGHLIGHT2
        Canvas c;
        uint8_t t[256]; uint16_t row[256];
        for (int i = 0; i < 256; i++) { t[i] = uint8_t(i); row[i] = uint16_t(i & 31); }
        begin(c, 8192, 2, 0x13, 0, 0, 16, 16); c.image(t, 256);
        begin(c, 9000, 5, 2, 32, 3, 256, 1); c.image(reinterpret_cast<uint8_t *>(row), 512);
        c.write(0x1C, 5 | 2 << 6 | 3 << 12); c.write(0x3B, 0x30 | 1 << 15 | 0x80ull << 32);
        c.write(6, tex0(8192, 2, 0x13, 4, 4, 1, 3, 9000, 2, 1, 0, 1)); c.write(8, 2 | 2 << 2 | 2 << 4 | 9 << 14 | 1ull << 24 | 15ull << 34);
        c.colour(128, 128, 128, 16);
        c.write(0, 6 | 1 << 4 | 1 << 8); c.uv(0, 0); c.at(0, 0); c.uv(16, 16); c.at(16, 16);
        CHECK(c.pixel(5, 2) == 0x30101038 && c.pixel(0, 2) == 0x30101020 && c.pixel(15, 2) == 0x30101058 && c.pixel(5, 0) == 0x301010B8, "%08X %08X %08X %08X", c.pixel(5, 2), c.pixel(0, 2),
              c.pixel(15, 2), c.pixel(5, 0));
        c.write(8, 0); c.uv(0, 0); c.at(0, 0); c.uv(16, 16); c.at(16, 16);
        CHECK(c.pixel(0, 2) == 0x00101010, "%08X", c.pixel(0, 2));      // colour 0 is transparent
    }
    {   // The palette memory: a palette that is overwritten after TEX0 has loaded it goes on being used; 4 bits, 16-bit colours, CSA
        Canvas c;
        uint16_t red[16], green[16]; uint8_t t[128];
        for (int i = 0; i < 16; i++) red[i] = 0x801F, green[i] = 0x83E0;
        memset(t, 0x33, sizeof t);
        begin(c, 8192, 1, 0x14, 0, 0, 16, 16); c.image(t, 128);
        begin(c, 9000, 1, 2, 0, 0, 8, 2); c.image(reinterpret_cast<uint8_t *>(red), 32);
        c.write(6, tex0(8192, 1, 0x14, 4, 4, 0, 1, 9000, 2, 0, 5, 1));
        begin(c, 9000, 1, 2, 0, 0, 8, 2); c.image(reinterpret_cast<uint8_t *>(green), 32);
        c.write(0, 6 | 1 << 4 | 1 << 8); c.box(0, 0, 16, 16);
        CHECK((c.pixel(4, 4) & 0xFFFFFF) == 0xF8, "%08X", c.pixel(4, 4));
        c.write(6, tex0(8192, 1, 0x14, 4, 4, 0, 1, 9000, 2, 0, 5, 1)); c.box(0, 0, 16, 16);
        CHECK((c.pixel(4, 4) & 0xFFFFFF) == 0xF800);
    }
    {   // Lines and points
        Canvas c;
        c.write(0, 1); c.colour(1, 0, 0); c.at(5, 5); c.at(15, 5); c.at(20, 30); c.at(20, 20); c.write(0, 0); c.at(40, 40);
        Bytes o = c.picture(0, 1, 0, 64, 64); int n = 0;
        for (size_t i = 0; i < o.size(); i += 4) n += o[i];
        CHECK(n == 21 && (c.pixel(40, 40) & 255) == 1 && (c.pixel(20, 30) & 255) == 1 && c.lines == 2, "%d pixels", n);
    }
}

// What a second reading of gs.cpp doubted
static void doubts()
{
    {   // SCANMSK: 2 leaves out the even rows, 3 the odd ones, for sprites, triangles and points; the game's two fields together fill a picture
        Canvas c;
        c.write(0, 6); c.write(0x22, 2); c.colour(20, 0, 0); c.box(0, 0, 8, 8); c.write(0x22, 3); c.colour(30, 0, 0); c.box(0, 0, 8, 8); c.write(0, 3); c.at(20, 0); c.at(30, 0); c.at(20, 10);
        c.write(0, 0); c.at(40, 4); c.at(40, 5); c.write(0x22, 0); c.at(41, 5);
        int wrong = 0;
        for (int y = 0; y < 8; y++) wrong += (c.pixel(3, y) & 255) != (y & 1 ? 20u : 30u) || (c.pixel(20, y) & 255) != (y & 1 ? 0u : 30u);
        CHECK(!wrong, "%d rows", wrong);
        CHECK(c.pixel(40, 4) && !c.pixel(40, 5) && c.pixel(41, 5) && c.unknown.empty());
    }
    {   // CLD 2 to 5 and CSA with 32-bit colours: three palettes of one colour each, a 4-bit texture whose texels are all 3
        Canvas c;
        uint8_t t[128]; memset(t, 0x33, sizeof t);
        begin(c, 8192, 1, 0x14, 0, 0, 16, 16); c.image(t, 128);
        auto palette = [&](int block, uint32_t colour) { uint32_t p[16]; for (auto &v : p) v = colour; begin(c, block, 1, 0, 0, 0, 8, 2); c.image(reinterpret_cast<uint8_t *>(p), 64); };
        auto shown = [&](int block, int csa, int cld) {
            c.write(6, tex0(8192, 1, 0x14, 4, 4, 1, 1, block, 0, 0, csa, cld)); c.write(0, 6 | 1 << 4 | 1 << 8); c.uv(0, 0); c.at(0, 0); c.uv(16, 16); c.at(16, 16); return c.pixel(4, 4); };
        palette(9000, 0x80000011); palette(9004, 0x40220000);
        CHECK(shown(9000, 0, 2) == 0x80000011 && shown(9004, 0, 0) == 0x80000011 && shown(9004, 0, 3) == 0x40220000);
        CHECK(shown(9000, 0, 4) == 0x40220000);         // CBP0 is 9000 already: nothing is loaded, although CLD 3 has put something else there
        palette(9004, 0x55); CHECK(shown(9004, 0, 5) == 0x40220000 && shown(9000, 0, 5) == 0x80000011 && shown(9004, 0, 5) == 0x55);
        CHECK(shown(9004, 7, 1) == 0x55 && shown(9000, 6, 1) == 0x80000011 && shown(0, 7, 0) == 0x55 && shown(0, 6, 0) == 0x80000011);
        c.write(0x16, 0x14ull << 20 | 9000ull << 37 | 9ull << 56 | 1ull << 61);     // TEX2: another palette, the rest of TEX0 stays
        CHECK((c.reg[6] & 0x3FFF) == 8192 && c.texture(c.reg[6], 0, dummy, dummy)[0] == 0x11);
    }
    {   // 256 colours of 16 bits in CSM1, whose places 8 to 15 and 16 to 23 are exchanged
        Canvas c;
        uint8_t t[256]; uint16_t p[256];
        for (int i = 0; i < 256; i++) { t[i] = uint8_t(i); p[(i & 0xE7) | (i & 8) << 1 | (i & 16) >> 1] = uint16_t(0x8000 | i); }
        begin(c, 8192, 2, 0x13, 0, 0, 16, 16); c.image(t, 256); begin(c, 9000, 1, 2, 0, 0, 16, 16); c.image(reinterpret_cast<uint8_t *>(p), 512);
        c.write(6, tex0(8192, 2, 0x13, 4, 4, 1, 1, 9000, 2, 0, 0, 1)); c.write(0, 6 | 1 << 4 | 1 << 8); c.uv(0, 0); c.at(0, 0); c.uv(16, 16); c.at(16, 16);
        int wrong = 0;
        for (uint32_t i = 0; i < 256; i++) wrong += (c.pixel(int(i & 15), int(i >> 4)) & 0xFFFFFF) != ((i & 31) << 3 | (i >> 5) << 11);
        CHECK(!wrong, "%d colours", wrong);
    }
    for (int dir = 0; dir < 4; dir++) {                 // Local to local onto itself, moved by 3, 2 or -3, -2: right when the direction goes away from the overlap
        Gs g;
        uint32_t t[256], w = 64;
        for (uint32_t i = 0; i < 256; i++) t[i] = i + 1;
        bool back = dir >> 1 & 1, up = dir & 1;         // DIR: 0 from the upper left, 1 lower left, 2 upper right, 3 lower right
        uint64_t sx = back ? 8 : 11, dx = back ? 11 : 8, sy = up ? 8 : 10, dy = up ? 10 : 8;
        begin(g, 0, 1, 0, int(sx), int(sy), 16, 16); g.image(reinterpret_cast<uint8_t *>(t), sizeof t);
        g.write(0x50, 1ull << 16 | 1ull << 48); g.write(0x51, sx | sy << 16 | dx << 32 | dy << 48 | uint64_t(dir) << 59); g.write(0x52, 16 | 16ull << 32); g.write(0x53, 2);
        Bytes o = g.texture(tex0(0, 1, 0, 6, 6, 1, 0), 0, dummy, dummy);
        int wrong = 0;
        for (size_t i = 0; i < 256; i++) { uint32_t v; memcpy(&v, &o[((dy + i / 16) * w + dx + i % 16) * 4], 4); wrong += v != t[i]; }
        CHECK(!wrong, "direction %d: %d pixels", dir, wrong);
    }
    {   // ADC in a strip by XYZ3 through A+D: the vertex counts; the order of a fan as the distortion draws it: two vertices without drawing, then four triangles
        Canvas c;
        c.write(0x42, 2 << 2 | 2 << 4 | 1 << 6 | 128ull << 32); c.write(0, 5 | 1 << 6); c.colour(9, 0, 0);
        auto quiet = [&](int x, int y) { c.write(0x0D, uint64_t(0x8000 + x * 16) | uint64_t(0x8000 + y * 16) << 16); };
        quiet(20, 20); quiet(10, 10); c.at(30, 10); c.at(30, 30); c.at(10, 30); c.at(10, 10);
        int wrong = 0;
        for (int y = 5; y < 35; y++) for (int x = 5; x < 35; x++) wrong += (c.pixel(x, y) & 255) != (x >= 10 && x < 30 && y >= 10 && y < 30 ? 9u : 0u);
        CHECK(!wrong && c.triangles == 4, "%d pixels, %ld triangles", wrong, c.triangles);
    }
    {   // The game's picture: 16 bits, 20 x 64 wide, depth in Z16 at page 140; depths beyond 16 bits stay at the greatest; the last pixel is where it belongs
        Canvas c(1280, 448, 2, 2);
        c.write(0x4E, 140 | 2 << 24); c.write(0x47, 0x50000); c.write(0, 6);
        c.colour(80, 0, 0); c.box(1270, 440, 1280, 448, 0x12345); c.colour(160, 0, 0); c.box(1270, 440, 1280, 448, 0xFFFE);
        CHECK((c.pixel(1023, 447) & 255) == 0);
        Bytes o = c.picture(0, 20, 2, 1280, 448);
        CHECK(o[(447 * 1280 + 1279) * 4] == 80 && o[(447 * 1280 + 1269) * 4] == 0);
        uint16_t last, z; memcpy(&last, &c.memory[140 * 8192 - 2], 2); memcpy(&z, &c.memory[139 * 8192 + 31 * 256 + 254], 2);
        CHECK(last == (0x8000 | 10) && z == last, "%04X", last);
        // doSuperSample: bilinear, two pixels become one; UV 16 on is the middle between two texels
        for (int x = 0; x < 64; x++) { c.colour(x & 1 ? 200 : 40, 0, 0); c.box(float(x), 0, float(x + 1), 64, 0xFFFF); }
        c.write(0x4C, 280 | 10 << 16); c.write(0x47, 0x31001); c.write(0x14, 0x61); c.write(6, tex0(0, 20, 2, 10, 10, 0, 1)); c.write(0, 0x116); c.uv(1, 1); c.at(0, 0); c.uv(65, 65); c.at(32, 32);
        CHECK((c.picture(280, 10, 0, 32, 32)[(5 * 32 + 5) * 4]) == 120);
    }
}

// Something to look at: a letter F as a texture (8 bits with a palette), upright, large and bilinear, and on a floor in perspective; a gouraud triangle, and a transparent box over it all
static void scene(const char *file)
{
    Canvas c(640, 448);
    Bytes t(64 * 64), palette(1024);
    for (int y = 0; y < 64; y++) for (int x = 0; x < 64; x++) {
        bool f = (x >= 16 && x < 26 && y >= 8 && y < 56) || (x >= 16 && x < 50 && y >= 8 && y < 18) || (x >= 16 && x < 40 && y >= 28 && y < 37);
        t[size_t(y * 64 + x)] = uint8_t(f ? 255 : ((x / 8 + y / 8) & 1 ? 100 : 0) + x);
    }
    for (int i = 0; i < 256; i++) {                     // entry i, at its place in a CSM1 palette
        size_t at = size_t((i & 0xE7) | (i & 8) << 1 | (i & 16) >> 1) * 4;
        palette[at] = uint8_t(i == 255 ? 255 : i); palette[at + 1] = uint8_t(i == 255 ? 220 : i / 2); palette[at + 2] = uint8_t(i == 255 ? 0 : 160 - i / 2); palette[at + 3] = 128;
    }
    begin(c, 12800, 2, 0x13, 0, 0, 64, 64); c.image(t.data(), t.size());
    begin(c, 12900, 1, 0, 0, 0, 16, 16); c.image(palette.data(), 1024);
    c.write(6, tex0(12800, 2, 0x13, 6, 6, 1, 0, 12900, 0, 0, 0, 1));
    c.write(0, 6); c.colour(40, 40, 60); c.box(0, 0, 640, 448);
    c.colour(128, 128, 128); c.write(0, 6 | 1 << 4 | 1 << 8);
    c.uv(0, 0); c.at(20, 20); c.uv(64, 64); c.at(84, 84);
    c.write(0x14, 1 << 5); c.uv(0, 0); c.at(100, 20); c.uv(64, 64); c.at(300, 220); c.write(0x14, 0);
    c.write(0x47, 0x50000); c.write(0, 4 | 1 << 4);
    auto v = [&](float s, float t0, float q, float x, float y) { uint32_t a[3]; float f[3] = {s * q, t0 * q, q};
                                                                  memcpy(a, f, 12);
                                                                  c.write(1, 0x80808080u | uint64_t(a[2]) << 32); c.write(2, a[0] | uint64_t(a[1]) << 32); c.at(x, y, uint32_t(q * 10000)); };
    v(0, 0, 0.25f, 240, 260); v(4, 0, 0.25f, 400, 260); v(0, 4, 1, 0, 440); v(4, 4, 1, 640, 440);
    c.write(0, 3 | 1 << 3); c.colour(255, 0, 0); c.at(460, 20, 5000); c.colour(0, 255, 0); c.at(620, 200, 5000); c.colour(0, 0, 255); c.at(330, 380, 5000);
    c.write(0x42, 0x44); c.write(0, 6 | 1 << 6); c.colour(255, 255, 255, 64); c.box(250, 120, 560, 300, 20000);
    CHECK((c.pixel(40, 40) & 0xFFFFFF) == 0xDCFF && (c.pixel(24, 40) & 0xFFFFFF) != 0xDCFF);
    CHECK((c.pixel(170, 150) & 0xFFFFFF) == 0xDCFF && (c.pixel(400, 400) & 0xFFFFFF) != 0x3C2828);
    CHECK(ps2::png(file, c.picture(0, 10, 0, 640, 448), 640, 448), "%s", file);
}

static void speed()
{
    Canvas c(640, 448);
    begin(c, 12800, 2, 0x13, 0, 0, 128, 128); Bytes t(128 * 128, 9); c.image(t.data(), t.size());
    c.write(6, tex0(12800, 2, 0x13, 7, 7, 1, 0, 12900, 0, 0, 0, 1)); c.write(0x14, 1 << 5); c.write(0x42, 0x44); c.write(0x47, 0x5000D);
    c.write(0, 3 | 1 << 3 | 1 << 4 | 1 << 5 | 1 << 6);
    auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < 50000; i++) {                   // of 40 pixels each, with everything on: seven times the picture
        float x = float(i * 37 % 620), y = float(i * 91 % 430);
        c.colour(128, 99, i & 255); c.write(2, 0x3F0000003E800000); c.at(x, y, 9); c.write(2, 0x3F0000003F000000); c.at(x + 10, y, 9); c.write(2, 0x3E8000003F000000); c.at(x + 4, y + 8, 9);
    }
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    printf("50000 triangles of 40 pixels, textured bilinear, blended, with fog and depth: %.0f ms\n", ms);
}

int main(int n, char **a)
{
    arrangement();
    transfers();
    drawing();
    doubts();
    scene(n > 1 ? a[1] : "build/port/t/test_gs.png");
    speed();
    printf("%d checks, %d failures\n", checks, failures);
    return failures != 0;
}
