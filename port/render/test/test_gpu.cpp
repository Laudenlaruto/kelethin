// The renderer without the game: packets made here for everything that the shaders and pipelines can do, each kind in a field of its own, and the picture read back. Run on two machines (or
// before and after a change), the pictures are compared number by number. No data of the game is needed.
//   c++ -std=c++20 -O2 -Wall -Wextra -I. port/render/test/test_gpu.cpp port/render/gpu.cpp port/graphics/{gs,vu1,chain}.cpp $(pkg-config --cflags --libs sdl3) -lz -o build/port/test_gpu
//   build/port/test_gpu write FILE [--window | --shown] [--png FOLDER]       --window: what present() shows, too, with a hidden window; --shown: with one to be seen, from another thread
//   build/port/test_gpu compare FILE FILE
// On Linux without a graphics card: SDL_VIDEODRIVER=offscreen VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.json
#include "../gpu.h"
#include "../programs.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <thread>

namespace render {
bool program(ps2::Vu1 &, int) { return false; }         // the VU's programs are not needed here
}

typedef std::vector<uint8_t> Bytes;
static int checks, failures;

// ---------------------------------------------------------------- packets
enum { PRIM = 0, RGBAQ, ST, UV, XYZ2 = 5, TEX0, CLAMP = 8, TEX1 = 0x14, XYOFFSET = 0x18, SCISSOR = 0x40, ALPHA = 0x42, TEST = 0x47, FRAME = 0x4C, ZBUF = 0x4E, BITBLTBUF = 0x50, TRXPOS, TRXREG, TRXDIR };
enum { TRIANGLE = 3, STRIP = 4, FAN = 5, SPRITE = 6, SMOOTH = 8, TEXTURED = 16, BLENDED = 64, TEXELS = 256 };
static const uint32_t BASE = 0x100000;
static Bytes memory(4 << 20);                           // the game's, as far as it is needed
static uint32_t used = 0;
static uint8_t *at(uint32_t a) { return &memory[a - BASE]; }
static uint32_t keep(const void *p, size_t n)
{
    const uint32_t a = BASE + used;
    memcpy(at(a), p, n), used += uint32_t(n + 63) & ~63u;
    return a;
}

struct Packet {
    std::vector<uint64_t> words;                        // pairs: a register's value, its address
    void set(int reg, uint64_t v) { words.push_back(v), words.push_back(uint64_t(reg)); }
    void color(int r, int g, int b, int a, float q = 1)
    {
        uint32_t w;
        memcpy(&w, &q, 4);
        set(RGBAQ, uint64_t(r) | uint64_t(g) << 8 | uint64_t(b) << 16 | uint64_t(a) << 24 | uint64_t(w) << 32);
    }
    void st(float s, float t)
    {
        uint32_t w[2];
        memcpy(w, &s, 4), memcpy(w + 1, &t, 4);
        set(ST, w[0] | uint64_t(w[1]) << 32);
    }
    void uv(float u, float v) { set(UV, uint64_t(u * 16) | uint64_t(v * 16) << 16); }
    void xyz(float x, float y, uint32_t z) { set(XYZ2, uint64_t((x + 1024) * 16) | uint64_t((y + 1024) * 16) << 16 | uint64_t(z) << 32); }
    void box(float x, float y, float w, float h, uint32_t z) { xyz(x, y, z), xyz(x + w, y + h, z); }
    void plain()                                        // the state that every field starts from
    {
        set(XYOFFSET, 1024 * 16 | uint64_t(1024 * 16) << 32), set(SCISSOR, 1279ull << 16 | 447ull << 48), set(FRAME, 20 << 16), set(ZBUF, 0), set(TEST, 1 << 16 | 1 << 17);
        set(ALPHA, 0x44), set(CLAMP, 0), set(TEX1, 1 << 5);
    }
    // as the GIF has it: a tag, then the pairs
    Bytes bytes() const
    {
        const uint64_t tag[2] = {words.size() / 2 | 1 << 15 | 1ull << 60, 0xE};
        Bytes b(16 + words.size() * 8);
        memcpy(&b[0], tag, 16), memcpy(&b[16], words.data(), words.size() * 8);
        return b;
    }
    void send(render::Gpu &g) const
    {
        const Bytes b = bytes();
        g.sent(0, keep(b.data(), b.size()), int(b.size() / 16));
    }
    // the same as a list for VIF1: one tag, whose upper half is the code that sends the rest on to the GIF
    uint32_t list() const
    {
        Bytes b = bytes();
        const uint32_t n = uint32_t(b.size() / 16), tag[4] = {7u << 28 | n, 0, 0, 0x50u << 24 | n};
        b.insert(b.begin(), (const uint8_t *)tag, (const uint8_t *)tag + 16);
        return keep(b.data(), b.size());
    }
};
static uint64_t tex0(uint64_t block, uint64_t width, uint64_t psm, uint64_t tw, uint64_t th, uint64_t tcc, uint64_t tfx, uint64_t palette = 0, uint64_t cld = 0)
{
    return block | width << 14 | psm << 20 | tw << 26 | th << 30 | tcc << 34 | tfx << 35 | palette << 37 | cld << 61;
}
static uint64_t region(uint64_t u0, uint64_t v0, uint64_t u1, uint64_t v1) { return 2 | 2 << 2 | u0 << 4 | u1 << 14 | v0 << 24 | v1 << 34; }
static void append(Bytes &b, const void *p, size_t n) { b.insert(b.end(), (const uint8_t *)p, (const uint8_t *)p + n); }
// A picture for the chip's memory
static void picture(Bytes &b, uint64_t block, uint64_t width, uint64_t psm, uint64_t w, uint64_t h, const Bytes &pixels)
{
    const uint64_t head[] = {4 | 1ull << 60, 0xE, block << 32 | width << 48 | psm << 56, BITBLTBUF, 0, TRXPOS, w | h << 32, TRXREG, 0, TRXDIR, pixels.size() / 16 | 1 << 15 | 2ull << 58, 0};
    append(b, head, sizeof head), append(b, pixels.data(), pixels.size());
}

// 64 x 64: squares of even colours, a slope, single pixels, and transparency that goes through all values
static Bytes squares()
{
    Bytes p;
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++) {
            const bool odd = (x / 8 + y / 8) & 1, fine = x >= 32 && y >= 32;
            p.push_back(uint8_t(fine ? (x ^ y) & 1 ? 250 : 5 : odd ? 200 : 40)), p.push_back(uint8_t(x * 4)), p.push_back(uint8_t(odd ? y * 4 : 255 - y * 4)), p.push_back(uint8_t(x * 2 + 2));
        }
    return p;
}

// ---------------------------------------------------------------- the first picture: ten fields across, eight down, 128 x 56 each
struct Field { std::string name; std::function<void(Packet &p, float x, float y)> draw; };
static const uint64_t TEXTURE = tex0(8192, 1, 0, 6, 6, 1, 0), LIGHT = tex0(8192, 1, 0, 6, 6, 1, 2), NO_ALPHA = tex0(8192, 1, 0, 6, 6, 0, 0);

// (The textures are moved a little: a pixel whose middle lies between two texels would get the one here and the other there.)
static void slopes(Packet &p, float x, float y, int kind)      // three ways to cover something
{
    p.set(PRIM, TRIANGLE | SMOOTH | kind);
    p.color(255, 30, 10, 128), p.st(0.0071f, 0.0083f), p.xyz(x + 4, y + 4, 100), p.color(20, 255, 60, 0), p.st(1.0071f, 0.0083f), p.xyz(x + 60, y + 9, 100);
    p.color(40, 50, 255, 200), p.st(0.4071f, 1.0083f), p.xyz(x + 22, y + 51, 100);
    p.set(PRIM, SPRITE | TEXELS | kind), p.color(150, 100, 60, 64), p.uv(0.3125f, 0.3125f), p.xyz(x + 64, y + 6, 100), p.uv(60.3125f, 44.3125f), p.xyz(x + 124, y + 50, 100);
}
static std::vector<Field> fields()
{
    std::vector<Field> all;
    // A, B, C, D of (A - B) * C + D, and the fixed factor
    static const struct { const char *name; unsigned a, b, c, d, fix; } blends[] = {
        {"mixed", 0, 1, 0, 1, 0}, {"added", 0, 2, 0, 1, 0}, {"subtracted", 2, 0, 0, 1, 0}, {"mixed by a number", 0, 1, 2, 1, 80}, {"added by a number", 0, 2, 2, 1, 128}, {"subtracted by a number", 2, 0, 2, 1, 100},
        {"what is there by alpha", 1, 2, 0, 2, 0}, {"mixed the other way", 1, 0, 0, 0, 0}, {"what is there made darker", 2, 1, 0, 1, 0}, {"colour by alpha", 0, 2, 0, 2, 0}};
    for (int textured = 0; textured < 3; textured++)
        for (const auto &b : blends) {
            all.push_back({std::string(textured == 2 ? "blend, light: " : textured ? "blend, texture: " : "blend: ") + b.name, [b, textured](Packet &p, float x, float y) {
                p.set(ALPHA, b.a | b.b << 2 | b.c << 4 | b.d << 6 | uint64_t(b.fix) << 32), p.set(TEX0, textured == 2 ? LIGHT : TEXTURE), p.set(TEX1, textured == 2 ? 0 : 1 << 5);
                slopes(p, x, y, BLENDED | (textured ? TEXTURED : 0));
            }});
        }
    static const char *const tests[] = {"depth: always", "depth: not behind", "depth: in front"};
    for (uint64_t z = 1; z <= 3; z++)
        for (uint64_t keep = 0; keep < 2; keep++)
            all.push_back({tests[z - 1], [z, keep](Packet &p, float x, float y) {
                p.set(PRIM, SPRITE), p.color(20, 20, 90, 128), p.box(x + 20, y + 4, 60, 40, 3017);
                p.set(TEST, 1 << 16 | z << 17), p.set(ZBUF, keep << 32);
                p.set(PRIM, TRIANGLE | SMOOTH), p.color(255, 0, 0, 128), p.xyz(x + 4, y + 10, 200), p.color(255, 255, 0, 128), p.xyz(x + 120, y + 14, 6000), p.color(255, 0, 255, 128), p.xyz(x + 50, y + 54, 2500);
                p.set(PRIM, SPRITE), p.color(0, 200, 0, 128), p.box(x + 40, y + 20, 70, 20, 3017);      // as far as the first one: here the last two differ
            }});
    for (uint64_t kind : {2, 6, 0, 1})
        all.push_back({kind == 2 ? "alpha: less" : kind == 6 ? "alpha: greater" : kind ? "alpha: always" : "alpha: never, colour alone", [kind](Packet &p, float x, float y) {
            p.set(TEST, 1 | kind << 1 | 70 << 4 | 1 << 12 | 1 << 16 | 2 << 17), p.set(TEX0, TEXTURE), p.set(TEX1, 0);
            slopes(p, x, y, TEXTURED);
            p.set(PRIM, SPRITE), p.color(0, 90, 90, 90), p.box(x + 30, y + 30, 70, 12, 50);              // behind, where depth was written
        }});
    all.push_back({"texture: mixed", [](Packet &p, float x, float y) { p.set(TEX0, TEXTURE), slopes(p, x, y, TEXTURED); }});
    all.push_back({"texture: pixels", [](Packet &p, float x, float y) { p.set(TEX0, TEXTURE), p.set(TEX1, 0), slopes(p, x, y, TEXTURED); }});
    all.push_back({"texture: light", [](Packet &p, float x, float y) { p.set(TEX0, LIGHT), slopes(p, x, y, TEXTURED); }});
    all.push_back({"texture: without alpha", [](Packet &p, float x, float y) { p.set(TEX0, NO_ALPHA), slopes(p, x, y, TEXTURED | BLENDED); }});
    for (uint64_t linear = 0; linear < 2; linear++)
        all.push_back({linear ? "texture: a part, mixed" : "texture: a part, pixels", [linear](Packet &p, float x, float y) {
            p.set(TEX0, TEXTURE), p.set(TEX1, linear << 5), p.set(CLAMP, region(8, 16, 39, 31)), slopes(p, x, y, TEXTURED);
        }});
    all.push_back({"texture: repeated, smaller", [](Packet &p, float x, float y) {
        p.set(TEX0, TEXTURE), p.set(PRIM, SPRITE | TEXTURED | TEXELS), p.color(128, 128, 128, 128), p.uv(10, 10), p.xyz(x + 4, y + 4, 9), p.uv(300, 250), p.xyz(x + 120, y + 52, 9);
    }});
    all.push_back({"texture: into the depth", [](Packet &p, float x, float y) {
        p.set(TEX0, TEXTURE), p.set(PRIM, STRIP | SMOOTH | TEXTURED);
        const float places[4][5] = {{4, 50, 0, 0, 1}, {124, 52, 2, 0, 1}, {40, 6, 0, 0.5f, 0.25f}, {84, 5, 0.5f, 0.5f, 0.25f}};
        for (auto &k : places)
            p.color(128, 128, int(k[0]), 128, k[4]), p.st(k[2], k[3]), p.xyz(x + k[0], y + k[1], 77);
    }});
    all.push_back({"kinds: lines and points", [](Packet &p, float x, float y) {
        p.set(PRIM, 1 | SMOOTH), p.color(255, 255, 255, 128), p.xyz(x + 5, y + 5, 9), p.color(255, 0, 0, 128), p.xyz(x + 100, y + 40, 9), p.xyz(x + 9, y + 45, 9), p.color(0, 255, 0, 128), p.xyz(x + 110, y + 45, 9);
        p.set(PRIM, 0), p.color(0, 0, 255, 128), p.xyz(x + 60, y + 9, 9), p.xyz(x + 70, y + 12, 9);
    }});
    all.push_back({"kinds: strip and fan", [](Packet &p, float x, float y) {
        for (int kind : {STRIP, FAN}) {
            p.set(PRIM, uint64_t(kind) | SMOOTH);
            for (int i = 0; i < 7; i++) {
                const float turn = float(i) * 0.9f, px = kind == STRIP ? float(4 + i * 9) : i ? 96 + 24 * std::cos(turn) : 96, py = kind == STRIP ? float(i & 1 ? 48 : 6 + i) : i ? 27 + 20 * std::sin(turn) : 27;
                p.color(i * 40, 255 - i * 30, i & 1 ? 255 : 20, 128), p.xyz(x + std::floor(px), y + std::floor(py), 9);
            }
        }
    }});
    all.push_back({"cut to a part", [](Packet &p, float x, float y) {
        p.set(SCISSOR, uint64_t(x + 11) | uint64_t(x + 90) << 16 | uint64_t(y + 9) << 32 | uint64_t(y + 39) << 48), p.set(TEX0, TEXTURE), slopes(p, x, y, TEXTURED);
    }});
    return all;
}
static const int WIDE = 128, HIGH = 56;

static void firstPicture(render::Gpu &g, const std::vector<Field> &all)
{
    Bytes b;
    picture(b, 8192, 1, 0, 64, 64, squares());
    g.sent(0, keep(b.data(), b.size()), int(b.size() / 16));
    Packet p;
    p.plain();
    for (int i = 0; i < 80; i++) {                      // a slope and an even part behind every field
        const float x = float(i % 10 * WIDE), y = float(i / 10 * HIGH);
        p.set(PRIM, STRIP | SMOOTH);
        p.color(60, 60, 60, 128), p.xyz(x, y, 0), p.color(220, 120, 60, 128), p.xyz(x + WIDE, y, 0), p.color(60, 140, 200, 128), p.xyz(x, y + HIGH, 0), p.color(200, 200, 200, 128), p.xyz(x + WIDE, y + HIGH, 0);
        p.set(PRIM, SPRITE), p.color(100, 100, 100, 128), p.box(x + 92, y, 36, HIGH, 0);
    }
    p.send(g);
    for (size_t i = 0; i < all.size(); i++) {
        Packet q;
        q.plain(), all[i].draw(q, float(i % 10 * WIDE), float(i / 10 * HIGH)), q.send(g);
    }
}

// ---------------------------------------------------------------- the second: as the game's lists come, with its textures, the shadow, a copied part of the picture
static const uint16_t PLACE = 0x2C04;                   // where the chip has the texture that is drawn; the shadow's page is the next one
static uint32_t gameTexture()
{
    Bytes palette, pixels, b;
    for (int i = 0; i < 256; i++)
        palette.push_back(uint8_t(i)), palette.push_back(uint8_t(255 - i)), palette.push_back(uint8_t(i * 7)), palette.push_back(uint8_t(64 + i / 4));
    for (int i = 0; i < 64 * 32; i++)
        pixels.push_back(uint8_t((i % 64) * 3 + i / 64 * 2));
    picture(b, 0, 1, 0, 16, 16, palette), picture(b, 0, 1, 0x13, 64, 32, pixels);
    const uint16_t size[5] = {64, 32, 0, uint16_t(b.size() / 16), 4};
    const uint32_t width = 1, packet = keep(b.data(), b.size());
    uint8_t t[32] = {};
    memcpy(t, size, sizeof size), memcpy(t + 12, &width, 4), memcpy(t + 16, &packet, 4);
    return keep(t, sizeof t);
}
static void secondPicture(render::Gpu &g, uint32_t texture, float moved, bool edge = false, bool full = false)
{
    static const Bytes vu(16384);
    std::vector<ps2::Record> records;
    // the third pair's value (at 64) is what draw() completes, the second one's (at 48) becomes a TEX0 that is not used here
    auto record = [&](const Packet &p, uint32_t flags, uint32_t texture, int list) { records.push_back({p.list(), flags, texture, list}); };
    auto start = [](int reg, uint64_t v) { Packet p; p.set(0x0F, 0), p.set(0x0F, 0), p.set(reg, v); return p; };
    const uint32_t page = (PLACE + 31u) & ~31u;
    Packet back;
    back.plain(), back.set(PRIM, STRIP | SMOOTH), back.color(90, 30, 30, 128), back.xyz(0, 0, 0), back.color(30, 90, 200, 128), back.xyz(1280, 0, 0);
    back.color(30, 200, 90, 128), back.xyz(0, 448, 0), back.color(220, 220, 90, 128), back.xyz(1280, 448, 0);
    record(back, 0, 0, 0);
    // one of the game's textures on something that moves
    Packet thing = start(0x0F, 0);
    thing.plain(), thing.set(TEX0, tex0(PLACE + 4, 1, 0x13, 6, 5, 1, 0, PLACE, 1)), thing.set(PRIM, TRIANGLE | TEXTURED | SMOOTH);
    static const float corners[3][4] = {{100, 60, 0, 0}, {400, 90, 1.5f, 0}, {180, 300, 0, 2}};
    for (auto &k : corners)
        thing.color(128, 100, int(k[1]) / 3, 128, 0.5f), thing.st((k[2] + moved / 400) * 0.5f, k[3] * 0.5f), thing.xyz(k[0] + moved, k[1] + moved / 2, 5000);
    record(thing, 0, texture, 1);
    // a shadow: drawn into its own picture, then laid over this one
    Packet shadow = start(FRAME, 2 << 16);
    shadow.set(XYOFFSET, 1024 * 16 | uint64_t(1024 * 16) << 32), shadow.set(SCISSOR, 127ull << 16 | 127ull << 48), shadow.set(ZBUF, 1ull << 32), shadow.set(TEST, 1 << 16 | 1 << 17);
    shadow.set(PRIM, SPRITE), shadow.color(0, 0, 0, 0), shadow.box(0, 0, 128, 128, 0), shadow.set(PRIM, TRIANGLE), shadow.color(200, 200, 255, 128), shadow.xyz(10, 20, 0), shadow.xyz(110, 40, 0), shadow.xyz(50, 120, 0);
    if (full)                                           // over all of its picture
        shadow.xyz(-200, -10, 0), shadow.xyz(400, -10, 0), shadow.xyz(60, 600, 0);
    record(shadow, 0x10, texture, 2);
    Packet laid = start(0x0F, 0);
    laid.plain(), laid.set(ALPHA, 2 | 0 << 2 | 2 << 4 | 1 << 6 | 100ull << 32), laid.set(TEX0, tex0(page, 2, 0, 7, 7, 1, 0)), laid.set(CLAMP, 5), laid.set(PRIM, SPRITE | TEXTURED | TEXELS | BLENDED);
    laid.color(128, 128, 128, 128), laid.uv(0, 0), laid.xyz(500, 100, 9000), laid.uv(128, 128), laid.xyz(800, 300, 9000);
    record(laid, 0, texture, 3);
    // a part of the picture once more, somewhere else; `edge`: one that lies half outside, of which only the inner part is shown
    Packet again = start(BITBLTBUF, 20 << 16 | 2ull << 48);
    again.set(TRXPOS, edge ? 1216 | 384 << 16 : 300 | 80 << 16), again.set(TRXREG, 128 | 128ull << 32), again.set(TRXDIR, 2), again.plain();
    again.set(TEX0, tex0(PLACE, 2, 0, 7, 7, 1, 0)), again.set(PRIM, SPRITE | TEXTURED | TEXELS), again.color(128, 128, 128, 128), again.uv(0, 0), again.xyz(900, 120, 9000), again.uv(edge ? 62 : 128, edge ? 62 : 128), again.xyz(1200, 400, 9000);
    record(again, 4, texture, 4);
    g.draw(records, vu.data(), PLACE);
}

// ---------------------------------------------------------------- what comes out
struct Shown { std::string name; int width, height; Bytes pixels; };
static std::vector<Shown> shown;

// A known colour at a place in the game's units, one apart at the most; below 0: it may be anything
static void expect(const char *what, const Shown &s, float x, float y, int r, int g, int b)
{
    const float view = std::max(1280.0f, 960.0f * float(s.width) / float(s.height)), side = (view - 1280) / 2;
    const uint8_t *p = &s.pixels[(size_t(y * float(s.height) / 448) * size_t(s.width) + size_t((x + side) * float(s.width) / view)) * 4];
    checks++;
    if (std::abs(p[0] - r) > 1 || (g >= 0 && std::abs(p[1] - g) > 1) || (b >= 0 && std::abs(p[2] - b) > 1))
        failures++, printf("%s, %s: %d %d %d, not %d %d %d\n", s.name.c_str(), what, p[0], p[1], p[2], r, g, b);
}
static size_t number(const std::vector<Field> &all, const char *name, size_t skip = 0)
{
    for (size_t i = 0; i < all.size(); i++)
        if (all[i].name == name && !skip--)
            return i;
    printf("no field %s\n", name), exit(1);
}

static int write(const char *file, bool window, bool seen, const char *folder)
{
    if (!SDL_Init(SDL_INIT_VIDEO))
        return printf("SDL: %s\n", SDL_GetError()), 1;
    const std::vector<Field> all = fields();
    static const int sizes[][2] = {{640, 896}, {640, 480}, {1280, 720}, {1920, 1344}};
    SDL_Window *w = window ? SDL_CreateWindow("test", 800, 600, seen ? 0 : SDL_WINDOW_HIDDEN) : nullptr;
    if (window && !w)
        return printf("no window: %s\n", SDL_GetError()), 1;
    std::string problem;
    auto g = render::Gpu::open(w, sizes[0][0], sizes[0][1], &problem);
    if (!g)
        return printf("%s\n", problem.c_str()), 1;
    g->memory = [](uint32_t a) { return a ? at(a) : nullptr; };
    for (auto &size : sizes) {
        const int wide = size[0], high = size[1];
        const std::string name = std::to_string(wide) + "x" + std::to_string(high);
        g->resize(wide, high), used = 0;
        auto take = [&](const std::string &what) { shown.push_back({what + " " + name, wide, high, g->picture()}); };
        firstPicture(*g, all), g->finish(), take("fields");
        const Shown s = shown.back();
        auto field = [&](const char *what, size_t skip, float x, float y, int r, int gr, int b) {
            const size_t n = number(all, what, skip);
            expect(what, s, float(n % 10 * WIDE) + x, float(n / 10 * HIGH) + y, r, gr, b);
        };
        // over the even 100 100 100 a sprite of 150 100 60 with alpha 64, a half
        field("depth: always", 0, 124, 50, 100, 100, 100);
        field("blend: mixed", 0, 110, 30, 125, 100, 80), field("blend: added", 0, 110, 30, 175, 150, 130), field("blend: subtracted", 0, 110, 30, 25, 50, 70);
        field("blend: mixed by a number", 0, 110, 30, 131, 100, 75), field("blend: added by a number", 0, 110, 30, 250, 200, 160), field("blend: subtracted by a number", 0, 110, 30, 0, 22, 53);
        field("blend: what is there by alpha", 0, 110, 30, 50, 50, 50), field("blend: mixed the other way", 0, 110, 30, 125, 100, 80), field("blend: what is there made darker", 0, 110, 30, 50, 50, 50);
        field("blend: colour by alpha", 0, 110, 30, 75, 50, 30);
        field("depth: always", 0, 50, 30, 0, 200, 0), field("depth: in front", 0, 25, 8, 20, 20, 90);
        field("depth: in front", 0, 45, 38, 20, 20, 90), field("depth: not behind", 0, 45, 38, 0, 200, 0);
        for (const char *what : {"texture: pixels", "alpha: always"})       // a texel of 200 by 150, and of 40
            field(what, 0, 110, 11, 234, -1, -1), field(what, 0, 110, 20, 47, -1, -1);
        field("alpha: never, colour alone", 0, 70, 35, 0, 90, 90), field("alpha: less", 0, 110, 20, 47, -1, -1), field("alpha: greater", 0, 110, 20, 100, 100, 100);
        field("cut to a part", 0, 110, 46, 100, 100, 100);
        if (g->counts.triangles < 300)
            failures++, printf("only %ld triangles\n", g->counts.triangles);
        // twice, so that there is something to stand in between
        g->between = true;
        const uint32_t texture = gameTexture();
        secondPicture(*g, texture, 0), g->finish(), take("lists");
        secondPicture(*g, texture, 40), g->finish(0.25f), take("lists, a quarter of the way");
        checks++;
        if (g->counts.followed < 0.5)
            failures++, printf("%s: nothing was followed\n", name.c_str());
        g->again(1), take("lists, all the way");
        expect("in the shadow", shown.back(), 600, 200, 0, 0, 0);
        g->between = false;
        secondPicture(*g, texture, 0), g->finish();
        const Bytes clean = g->picture();
        secondPicture(*g, texture, 0, false, true), g->finish(), secondPicture(*g, texture, 0), g->finish();
        checks++;
        if (g->picture() != clean)
            failures++, printf("%s: something of the shadow before is left\n", name.c_str());
        secondPicture(*g, texture, 0, true), g->finish(), take("lists, copied at the edge");
        if (window) {                                   // as present() shows it: in colours, mixed with the one before, and something laid over it
            Bytes over;
            for (int i = 0; i < 200 * 100; i++)
                over.push_back(uint8_t(i % 200)), over.push_back(uint8_t(i / 200 * 2)), over.push_back(90), over.push_back(uint8_t(i % 200 < 100 ? 255 : i / 200 * 2));
            bool there = false;
            std::thread([&] {                           // as the program shows the pictures in between
                there = g->present({1.2f, 0.8f, 1, 1});
                for (int i = 1; i < 30; i++)
                    g->again(1), there = g->present({1, 1, 1, 0}) && there;     // nothing of the new one: it stays as it is
            }).join();
            g->overlay(over, 200, 100), g->present({1, 1, 0.5f, 0.5f});
            shown.push_back({"shown " + name, 800, 600, g->screen(800, 600)});
            checks++;
            if (there != seen)
                failures++, printf("%s: the window was %s\n", name.c_str(), there ? "drawn into, though hidden" : "not drawn into");
            g->overlay({}, 0, 0);
            // the night of the start screen: the sky alone, half of it there, all of it, and the next picture; then everything as before
            const auto take = [&](const std::string &what) { shown.push_back({what + name, 800, 600, g->screen(800, 600)}); };
            g->present({}), take("before the night ");
            const Bytes plain = shown.back().pixels;
            g->night.on = true, g->night.count = 2, g->night.glowX = 0.1f, g->night.glowY = 0.5f, g->night.glow = 1;
            g->night.lights[0] = {0.45f, 0.4f, 1, false}, g->night.lights[1] = {0.8f, 0.65f, 1, true};
            g->night.town = 0, g->finish(), g->present({0, 0, 0, 1}), take("night, nothing there ");      // (the game's colours do not count)
            auto light = [&](float x, float y) {        // around a place
                int sum = 0;
                for (int v = -2; v <= 2; v++)
                    for (int u = -2; u <= 2; u++)
                        sum += shown.back().pixels[size_t((int(y * 600) + v) * 800 + int(x * 800) + u) * 4 + 1];
                return sum / 25;
            };
            // the picture stands in the middle of 800 x 600; the moon is 250 of 1080 lines to the right of the middle
            const float picture = float(wide) / float(high), across = picture > 800.0f / 600 ? 800 : 600 * picture, lines = across / picture;
            const float mx = 0.5f + 250 * lines / 1080 / 800, my = 0.5f + (262 - 540) * lines / 1080 / 600;
            checks++;
            if (mx < 0.95f && (light(mx, my) < 120 || light(mx, my) < 2 * light(0.3f, 0.35f)))
                failures++, printf("%s: no moon in the night: %d, beside it %d\n", name.c_str(), light(mx, my), light(0.3f, 0.35f));
            const Bytes alone = shown.back().pixels;
            g->night.town = 0.5f, g->finish(), g->present({}), take("night, half there ");
            g->night.town = 1, g->night.time = 3600, g->finish(), g->present({}), take("night ");
            g->night.time += 1 / 60.0f, g->finish(), g->present({}), take("night, the next one ");
            checks++;
            if (alone == shown.back().pixels)
                failures++, printf("%s: the night does not show the picture\n", name.c_str());
            g->night.on = false, g->finish(), g->present({});
            checks++;
            if (g->screen(800, 600) != plain)
                failures++, printf("%s: something of the night is left\n", name.c_str());
        }
        g->forget();
        if (&size == &sizes[0] || &size == &sizes[3]) { // a player's own textures, with smaller copies of themselves: here the same ones again, drawn small and large
            const std::string own = std::string(file) + "-textures";
            SDL_CreateDirectory(own.c_str());
            g->choice.written = own, firstPicture(*g, all), g->finish(), g->forget(), g->choice.written.clear();
            g->choice.textures = own, firstPicture(*g, all), g->finish(), take("fields, own textures"), g->forget(), g->choice.textures.clear();
            int count = 0;
            char **names = SDL_GlobDirectory(own.c_str(), "*.png", 0, &count);
            for (int i = 0; i < count; i++)
                SDL_RemovePath((own + "/" + names[i]).c_str());
            SDL_free(names), SDL_RemovePath(own.c_str());
            checks++;
            if (!count || (wide < 1280 && shown.back().pixels == s.pixels))
                failures++, printf("the own textures were not taken\n");
        }
    }
    g.reset();
    FILE *f = fopen(file, "wb");
    if (!f)
        return printf("%s cannot be written\n", file), 1;
    for (const Shown &s : shown) {
        fprintf(f, "%d %d %s\n", s.width, s.height, s.name.c_str()), fwrite(s.pixels.data(), 1, s.pixels.size(), f);
        if (folder)
            ps2::png((std::string(folder) + "/" + s.name + ".png").c_str(), s.pixels, s.width, s.height);
    }
    fclose(f);
    printf("%zu pictures, %d checks, %d failures\n", shown.size(), checks, failures);
    return failures != 0;
}

// ---------------------------------------------------------------- two files beside each other
static std::vector<Shown> load(const char *file)
{
    std::vector<Shown> all;
    FILE *f = fopen(file, "rb");
    char name[200];
    Shown s;
    while (f && fscanf(f, "%d %d %199[^\n]", &s.width, &s.height, name) == 3 && fgetc(f) == '\n') {
        s.name = name, s.pixels.resize(size_t(s.width * s.height * 4));
        if (fread(s.pixels.data(), 1, s.pixels.size(), f) != s.pixels.size())
            break;
        all.push_back(s);
    }
    if (f)
        fclose(f);
    return all;
}
static int compare(const char *one, const char *two)
{
    const std::vector<Shown> a = load(one), b = load(two);
    const std::vector<Field> all = fields();
    if (a.empty() || a.size() != b.size())
        return printf("%zu and %zu pictures\n", a.size(), b.size()), 1;
    long different = 0, more = 0, alone = 0;
    for (size_t n = 0; n < a.size(); n++) {
        if (a[n].name != b[n].name || a[n].pixels.size() != b[n].pixels.size())
            return printf("%s is not %s\n", a[n].name.c_str(), b[n].name.c_str()), 1;
        struct Sum { long pixels = 0, by1 = 0, by2 = 0, more = 0, alone = 0; int most = 0, x = 0, y = 0; };
        std::map<std::string, Sum> sums;
        const int w = a[n].width, h = a[n].height;
        const float view = std::max(1280.0f, 960.0f * float(w) / float(h)), side = (view - 1280) / 2;
        // whether a pixel of one picture lies between what the other has around the same place: then the two only disagree about where something ends
        auto around = [&](const Bytes &one, const Bytes &other, int x, int y) {
            for (int c = 0; c < 3; c++) {
                int least = 255, most = 0;
                for (int v = std::max(y - 1, 0); v <= std::min(y + 1, h - 1); v++)
                    for (int u = std::max(x - 1, 0); u <= std::min(x + 1, w - 1); u++)
                        least = std::min<int>(least, other[size_t((v * w + u) * 4 + c)]), most = std::max<int>(most, other[size_t((v * w + u) * 4 + c)]);
                const int is = one[size_t((y * w + x) * 4 + c)];
                if (is < least - 2 || is > most + 2)
                    return false;
            }
            return true;
        };
        for (int i = 0; i < w * h; i++) {
            int d = 0;
            for (int c = 0; c < 4; c++)
                d = std::max(d, std::abs(a[n].pixels[size_t(i * 4 + c)] - b[n].pixels[size_t(i * 4 + c)]));
            std::string what = "all";
            if (a[n].name.rfind("fields", 0) == 0) {
                const float x = (float(i % w) + 0.5f) * view / float(w) - side;
                const size_t k = size_t(float(i / w) * 448 / float(h)) / HIGH * 10 + size_t(std::max(0.0f, x)) / WIDE;
                what = x < 0 || x >= 1280 ? "the sides" : k < all.size() ? all[k].name : "behind";
            }
            Sum &s = sums[what];
            s.pixels++, s.by1 += d == 1, s.by2 += d == 2, s.more += d > 2, different += d != 0, more += d > 2;
            if (d > 2 && !(around(a[n].pixels, b[n].pixels, i % w, i / w) && around(b[n].pixels, a[n].pixels, i % w, i / w)))
                s.alone++, alone++;
            if (d > s.most)
                s.most = d, s.x = i % w, s.y = i / w;
        }
        for (auto &[what, s] : sums)
            if (s.most)
                printf("%-38s %-42s %7ld pixels: %6ld by 1, %5ld by 2, %4ld by more, %3ld of them unlike all around; at most %3d (at %d, %d)\n", a[n].name.c_str(), what.c_str(), s.pixels, s.by1, s.by2, s.more, s.alone,
                       s.most, s.x, s.y);
    }
    printf("%zu pictures: %ld pixels differ, %ld of them by more than 2, %ld of these unlike all around them\n", a.size(), different, more, alone);
    return different != 0;
}

int main(int argc, char **argv)
{
    if (argc > 3 && !strcmp(argv[1], "compare"))
        return compare(argv[2], argv[3]);
    if (argc < 3 || strcmp(argv[1], "write"))
        return printf("test_gpu write FILE [--window | --shown] [--png FOLDER], or test_gpu compare FILE FILE\n"), 2;
    bool window = false, seen = false;
    const char *folder = nullptr;
    for (int i = 3; i < argc; i++)
        if (!strcmp(argv[i], "--window")) window = true;
        else if (!strcmp(argv[i], "--shown")) window = seen = true;
        else if (!strcmp(argv[i], "--png") && i + 1 < argc) folder = argv[++i];
    return write(argv[2], window, seen, folder);
}
