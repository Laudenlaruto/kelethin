// The PS2's graphics chip (GS) as a reference: registers, local memory in its real arrangement, transfers, textures with palettes, and the drawing itself, pixel by pixel. See ps2draw.h.
//
// What is simplified: textures always use mip level 0, and MMAG alone decides between nearest and bilinear; no antialiasing of edges (AA1); no transfer from local memory
// to the host. The chip steps colours and texture coordinates with registers of limited width that are not documented; here they are planes in double precision, cut off at the pixel.
// A difference of 1 in a colour from the real chip is therefore possible. Lines and points follow a plain rule (nearest pixel, the end left out), not a measured one.
#include "ps2draw.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <zlib.h>

namespace ps2 {
namespace {

enum { PRIM = 0x00, RGBAQ, ST, UV, XYZF2, XYZ2, TEX0_1, TEX0_2, CLAMP_1, CLAMP_2, FOG, XYZF3 = 0x0C, XYZ3, NOP = 0x0F, TEX1_1 = 0x14, TEX1_2, TEX2_1, TEX2_2, XYOFFSET_1, XYOFFSET_2,
       PRMODECONT, PRMODE, TEXCLUT, SCANMSK = 0x22, MIPTBP1_1 = 0x34, TEXA = 0x3B, FOGCOL = 0x3D, TEXFLUSH = 0x3F, SCISSOR_1, SCISSOR_2, ALPHA_1, ALPHA_2, DIMX, DTHE, COLCLAMP,
       TEST_1, TEST_2, PABE, FBA_1, FBA_2, FRAME_1, FRAME_2, ZBUF_1, ZBUF_2,
       BITBLTBUF, TRXPOS, TRXREG, TRXDIR, HWREG, SIGNAL = 0x60, FINISH, LABEL };
enum { CT32 = 0, CT24 = 1, CT16 = 2, CT16S = 0x0A, T8 = 0x13, T4 = 0x14, T8H = 0x1B, T4HL = 0x24, T4HH = 0x2C, Z32 = 0x30, Z24, Z16, Z16S = 0x3A };

inline uint32_t field(uint64_t v, int at, int bits) { return uint32_t(v >> at) & ((1u << bits) - 1); }

// ---------------------------------------------------------------- local memory
// A page has 8 KB and 32 blocks, a block 256 bytes and 4 columns, a column 64 bytes. Bases are block numbers; buffers are rows of pages. In all formats the place inside a page is
// (something that depends on x only) XOR (something that depends on y only), which is what makes this quick: 8 and 4 bits exchange the halves of a column in every other pair of rows,
// and that is one bit of x turned over by a bit of y.
struct Format {
    int unit;                       // what an index counts: 0 words, 1 halfwords, 2 bytes, 3 half bytes
    int bits, shift;                // of a pixel, and where it is in its unit (CT24, T8H, T4HL and T4HH are parts of a word)
    int wide, high;                 // a page in pixels, as powers of two
    uint32_t mask;
    uint32_t x[2048], y[128];       // x with the pages to the left in it, y inside the page

    Format(int psm)
    {
        bool z = psm >= 0x30, s = (psm & 15) == 10;
        unit = 0; bits = 32; shift = 0;
        switch (psm) {
        case CT24: case Z24: bits = 24; break;
        case CT16: case CT16S: case Z16: case Z16S: unit = 1; bits = 16; break;
        case T8: unit = 2; bits = 8; break;
        case T4: unit = 3; bits = 4; break;
        case T8H: bits = 8; shift = 24; break;
        case T4HL: bits = 4; shift = 24; break;
        case T4HH: bits = 4; shift = 28; break;
        }
        mask = bits == 32 ? ~0u : (1u << bits) - 1;
        wide = unit < 2 ? 6 : 7;
        high = unit == 0 ? 5 : unit == 3 ? 7 : 6;
        for (int i = 0; i < 2048; i++) x[i] = uint32_t(i >> wide) * (2048u << unit) + place(i & ((1 << wide) - 1), 0, z, s);
        for (int i = 0; i < 128; i++) y[i] = place(0, i & ((1 << high) - 1), z, s) ^ place(0, 0, z, s);
    }
    // The index of a pixel in its page
    uint32_t place(int px, int py, bool z, bool s) const
    {
        int bw = unit == 0 || unit == 1 ? 3 + unit : unit == 2 ? 4 : 5, bh = unit < 2 ? 3 : 4;       // the block's size: 8x8, 16x8, 16x16, 32x16
        int bx = px >> bw, by = py >> bh, cx = px & ((1 << bw) - 1), cy = py & ((1 << bh) - 1), block;
        if (unit == 0 || unit == 2)                 // 8 by 4 blocks:  0 1 4 5 16 17 20 21 / 2 3 6 7 ... / 8 9 12 13 ... / 10 11 14 15 ...
            block = (bx & 1) | (by & 1) << 1 | (bx & 2) << 1 | (by & 2) << 2 | (bx & 4) << 2;
        else if (!s)                                // 4 by 8 blocks:  0 2 8 10 / 1 3 9 11 / 4 6 12 14 / 5 7 13 15 / 16 ...
            block = (by & 1) | (bx & 1) << 1 | (by & 2) << 1 | (bx & 2) << 2 | (by & 4) << 2;
        else                                        // CT16S:          0 2 16 18 / 1 3 17 19 / 8 10 24 26 / 9 ... / 4 6 20 22 / ...
            block = (by & 1) | (bx & 1) << 1 | (by & 4) | (by & 2) << 2 | (bx & 2) << 3;
        if (z) block ^= 24;
        int rows = unit < 2 ? 2 : 4, column = cy / rows, r = cy % rows, part = 0;
        int wx = cx & 7;                            // the word of the column: 0 1 4 5 8 9 12 13 / 2 3 6 7 10 11 14 15
        if (unit == 1) part = cx >> 3;              // left eight pixels in the low halves, right eight in the high ones
        if (unit >= 2) {                            // two rows in the even bytes, two in the odd ones, with x moved by four in the second pair, or in the first in odd columns
            part = (cx >> 3) * 2 + (r >> 1);
            if ((r >> 1) ^ (column & 1)) wx ^= 4;
        }
        uint32_t word = uint32_t(block * 64 + column * 16 + ((wx & 1) | (r & 1) << 1 | (wx & 6) << 1));
        return (word << unit) + uint32_t(part);
    }
};
const Format *format(int psm)
{
    struct All {
        const Format *of[64] = {};
        All() { for (int p : {CT32, CT24, CT16, CT16S, T8, T4, T8H, T4HL, T4HH, Z32, Z24, Z16, Z16S}) of[p] = new Format(p); }
    };
    static const All all;
    return all.of[psm & 63];
}
inline uint32_t load(const uint8_t *m, const Format &f, uint32_t i)
{
    switch (f.unit) {
    case 0: { uint32_t w; memcpy(&w, m + i * 4, 4); return w >> f.shift & f.mask; }
    case 1: { uint16_t h; memcpy(&h, m + i * 2, 2); return h; }
    case 2: return m[i];
    default: return m[i >> 1] >> (i & 1) * 4 & 15;
    }
}
inline void store(uint8_t *m, const Format &f, uint32_t i, uint32_t v)
{
    switch (f.unit) {
    case 0: {
        uint32_t w, k = f.mask << f.shift;
        memcpy(&w, m + i * 4, 4); w = (w & ~k) | (v << f.shift & k); memcpy(m + i * 4, &w, 4);
        break;
    }
    case 1: { uint16_t h = uint16_t(v); memcpy(m + i * 2, &h, 2); break; }
    case 2: m[i] = uint8_t(v); break;
    default: { int s = int(i & 1) * 4; m[i >> 1] = uint8_t((m[i >> 1] & ~(15 << s)) | (v & 15) << s); }
    }
}
struct Buffer {
    const Format *f = nullptr;
    uint32_t base = 0, pitch = 0, wrap = 0;             // in units of the format

    Buffer() {}
    Buffer(uint32_t block, uint32_t width, int psm) : f(format(psm))        // width in units of 64 pixels
    {
        if (!f) f = format(CT32);
        base = block * (64u << f->unit);
        pitch = (f->wide == 7 ? width >> 1 : width) * (2048u << f->unit);
        wrap = (1u << (20 + f->unit)) - 1;
    }
    uint32_t row(int y) const { return base + uint32_t(y >> f->high) * pitch; }
    uint32_t at(uint32_t row, int x, int y) const { return (row + (f->x[x & 2047] ^ f->y[y & 127])) & wrap; }
    uint32_t get(const uint8_t *m, int x, int y) const { return load(m, *f, at(row(y), x, y)); }
    void put(uint8_t *m, int x, int y, uint32_t v) const { store(m, *f, at(row(y), x, y), v); }
};

// ---------------------------------------------------------------- the palette memory
// The chip reads palettes from a memory of its own (1 KB), which a write to TEX0 or TEX2 fills when CLD says so. It is kept behind the 4 MB of `memory`, so that it is copied with it.
const size_t SIZE = 4 << 20;
struct Extra { uint16_t clut[512]; uint32_t cbp[2]; };
inline Extra &extra(Gs &g) { return *reinterpret_cast<Extra *>(g.memory.data() + SIZE); }

int indexBits(int psm) { return psm == T8 || psm == T8H ? 8 : psm == T4 || psm == T4HL || psm == T4HH ? 4 : 0; }

void loadPalette(const uint8_t *memory, uint64_t tex0, uint64_t texclut, uint16_t *clut)
{
    int bits = indexBits(int(field(tex0, 20, 6))), cpsm = int(field(tex0, 51, 4)), csa = int(field(tex0, 56, 5));
    bool line = field(tex0, 55, 1);                     // CSM2: a row of a picture
    if (!bits) return;
    Buffer b(field(tex0, 37, 14), line ? field(texclut, 0, 6) : 1, cpsm);
    for (int i = 0; i < 1 << bits; i++) {
        int x, y;
        if (line) x = int(field(texclut, 6, 6)) * 16 + i, y = int(field(texclut, 12, 10));
        else if (bits == 8) x = (i & 7) | (i & 16) >> 1, y = (i >> 5) * 2 + (i >> 3 & 1);        // CSM1: 16 by 16, entries 8 to 15 below 0 to 7
        else x = i & 7, y = i >> 3;
        uint32_t v = b.get(memory, x, y);
        if (b.f->unit == 1) clut[(csa * 16 + i) & 511] = uint16_t(v);
        else {
            int at = ((csa & 15) * 16 + i) & 255;       // 32 bits: the low halves in the first half of the palette memory, the high ones in the second
            clut[at] = uint16_t(v); clut[at + 256] = uint16_t(v >> 16);
        }
    }
}

// ---------------------------------------------------------------- textures
inline uint32_t from16(uint32_t v) { return (v & 0x1F) << 3 | (v & 0x3E0) << 6 | (v & 0x7C00) << 9; }        // without alpha
inline uint32_t clampedTo(int v) { return uint32_t(v < 0 ? 0 : v > 255 ? 255 : v); }

struct Texture {
    const uint8_t *m;
    Buffer b;
    int width, height, index, kind;                     // kind of the colour, behind the palette if there is one: 32, 24 or 16
    int clutAt;
    const uint16_t *clut;
    uint32_t ta0, ta1; bool aem;
    int wrap[2] = {}, low[2] = {}, high[2] = {}, size[2];

    Texture() {}
    Texture(const uint8_t *memory, uint64_t tex0, uint64_t texa, const uint16_t *palette) : m(memory), clut(palette)
    {
        int psm = int(field(tex0, 20, 6)), cpsm = int(field(tex0, 51, 4));
        b = Buffer(field(tex0, 0, 14), field(tex0, 14, 6), psm);
        width = 1 << std::min(10u, field(tex0, 26, 4)); height = 1 << std::min(10u, field(tex0, 30, 4));
        size[0] = width; size[1] = height;
        index = indexBits(psm);
        kind = index ? ((cpsm & 7) == 2 ? 16 : 32) : b.f->bits;
        clutAt = int(field(tex0, 56, 5)) * 16;
        ta0 = field(texa, 0, 8) << 24; ta1 = field(texa, 32, 8) << 24; aem = field(texa, 15, 1);
    }
    uint32_t texel(int x, int y) const                  // RGBA, red in the low byte
    {
        return colour(b.get(m, x, y));
    }
    uint32_t colour(uint32_t v) const                   // of what stands in the memory
    {
        if (index) {
            if (kind == 16) v = clut[(uint32_t(clutAt) + v) & 511];
            else { uint32_t at = (uint32_t(clutAt) + v) & 255; v = clut[at] | uint32_t(clut[at + 256]) << 16; }
        }
        if (kind == 32) return v;
        if (kind == 24) return v | (aem && !v ? 0 : ta0);
        return from16(v) | (v & 0x8000 ? ta1 : aem && !v ? 0 : ta0);
    }
    int wrapped(int v, int axis) const
    {
        switch (wrap[axis]) {
        case 0: return v & (size[axis] - 1);
        case 1: return v < 0 ? 0 : v >= size[axis] ? size[axis] - 1 : v;
        case 2: return v < low[axis] ? low[axis] : v > high[axis] ? high[axis] : v;
        default: return (v & low[axis]) | high[axis];
        }
    }
    uint32_t sample(int u, int v, bool linear) const    // 4 fractional bits
    {
        if (!linear) return texel(wrapped(u >> 4, 0), wrapped(v >> 4, 1));
        u -= 8; v -= 8;
        int x0 = wrapped(u >> 4, 0), x1 = wrapped((u >> 4) + 1, 0), y0 = wrapped(v >> 4, 1), y1 = wrapped((v >> 4) + 1, 1);
        uint32_t fx = u & 15, fy = v & 15, a = texel(x0, y0), b = texel(x1, y0), c = texel(x0, y1), d = texel(x1, y1), r = 0;
        for (int s = 0; s < 32; s += 8)
            r |= (((a >> s & 255) * (16 - fx) + (b >> s & 255) * fx) * (16 - fy) + ((c >> s & 255) * (16 - fx) + (d >> s & 255) * fx) * fy) >> 8 << s;
        return r;
    }
};

// ---------------------------------------------------------------- drawing
enum { AZ, AR, AG, AB, AA, AF, AS, AT, AQ, ATTRIBUTES };
struct Draw {                                           // the registers of one primitive, taken apart
    uint8_t *m;
    int type, x0, y0, x1, y1;                           // the scissor, both ends in it
    int skip;                                           // SCANMSK: 0 leaves out the even rows of the frame buffer, 1 the odd ones, -1 none
    bool gouraud, textured, fog, blend, fst;
    // texture
    Texture t; bool linear, tcc; int tfx;
    // tests
    bool ate, date, datm, zread, zwrite; int atst, aref, afail, ztst;
    // buffers
    Buffer frame, z; uint32_t zmax, keep, fba, keepAll;
    int fogr, fogg, fogb;
    int ba, bb, bc, bd, fix; bool pabe, clamp, dither;
    int dm[4][4];

    Draw(Gs &g, uint32_t mode)
    {
        const uint64_t *r = g.reg;
        int c = int(field(mode, 9, 1));
        m = g.memory.data();
        gouraud = field(mode, 3, 1); textured = field(mode, 4, 1); fog = field(mode, 5, 1); blend = field(mode, 6, 1); fst = field(mode, 8, 1);
        uint64_t v = r[SCISSOR_1 + c];
        x0 = int(field(v, 0, 11)); x1 = int(field(v, 16, 11)); y0 = int(field(v, 32, 11)); y1 = int(field(v, 48, 11));
        skip = field(r[SCANMSK], 1, 1) ? int(field(r[SCANMSK], 0, 1)) : -1;     // the game writes the two fields of its 2D pictures with it in full frame mode
        if (textured) {
            t = Texture(m, r[TEX0_1 + c], r[TEXA], extra(g).clut);
            tcc = field(r[TEX0_1 + c], 34, 1); tfx = int(field(r[TEX0_1 + c], 35, 2));
            linear = field(r[TEX1_1 + c], 5, 1);
            v = r[CLAMP_1 + c];
            t.wrap[0] = int(field(v, 0, 2)); t.wrap[1] = int(field(v, 2, 2));
            t.low[0] = int(field(v, 4, 10)); t.high[0] = int(field(v, 14, 10)); t.low[1] = int(field(v, 24, 10)); t.high[1] = int(field(v, 34, 10));
        }
        v = r[TEST_1 + c];
        ate = field(v, 0, 1); atst = int(field(v, 1, 3)); aref = int(field(v, 4, 8)); afail = int(field(v, 12, 2)); date = field(v, 14, 1); datm = field(v, 15, 1);
        ztst = field(v, 16, 1) ? int(field(v, 17, 2)) : 1;
        v = r[ZBUF_1 + c];
        z = Buffer(field(v, 0, 9) * 32, field(r[FRAME_1 + c], 16, 6), int(0x30 | field(v, 24, 4)));
        zmax = z.f->mask; zread = ztst >= 2;
        zwrite = !field(v, 32, 1) && field(r[TEST_1 + c], 16, 1);           // with ZTE off, which is not allowed, the chip does not write depth either
        v = r[FRAME_1 + c];
        frame = Buffer(field(v, 0, 9) * 32, field(v, 16, 6), int(field(v, 24, 6)));
        keep = uint32_t(v >> 32);
        if (frame.f->bits == 24) keep |= 0xFF000000;
        keepAll = frame.f->bits == 24 ? 0xFF000000 : 0;
        if (date && frame.f->bits == 24) date = false;                      // no alpha there: every pixel passes
        fba = field(r[FBA_1 + c], 0, 1) << 31;
        v = r[FOGCOL]; fogr = int(field(v, 0, 8)); fogg = int(field(v, 8, 8)); fogb = int(field(v, 16, 8));
        v = r[ALPHA_1 + c]; ba = int(field(v, 0, 2)); bb = int(field(v, 2, 2)); bc = int(field(v, 4, 2)); bd = int(field(v, 6, 2)); fix = int(field(v, 32, 8));
        pabe = field(r[PABE], 0, 1); clamp = field(r[COLCLAMP], 0, 1);
        dither = field(r[DTHE], 0, 1) && frame.f->bits == 16;
        if (dither)
            for (int i = 0; i < 16; i++) { int d = int(field(r[DIMX], i * 4, 3)); dm[i >> 2][i & 3] = d > 3 ? d - 8 : d; }
    }

    bool alphaPasses(int a) const
    {
        switch (atst) {
        case 0: return false;
        case 1: return true;
        case 2: return a < aref;
        case 3: return a <= aref;
        case 4: return a == aref;
        case 5: return a >= aref;
        case 6: return a > aref;
        default: return a != aref;
        }
    }

    // One pixel. Whatever fails the depth or destination alpha test writes nothing at all, so these come first, before the work with the texture.
    inline void pixel(uint32_t frow, uint32_t zrow, int x, int y, const double *v)
    {
        double dz = v[AZ] + 1.0 / 1024;
        uint32_t depth = dz <= 0 ? 0 : dz >= zmax ? zmax : uint32_t(dz), zat = z.at(zrow, x, y);
        if (ztst != 1) {
            if (!ztst) return;
            uint32_t old = load(m, *z.f, zat);
            if (ztst == 2 ? depth < old : depth <= old) return;
        }
        uint32_t at = frame.at(frow, x, y), old = load(m, *frame.f, at);
        bool half = frame.f->unit == 1;
        uint32_t dest = half ? from16(old) | (old & 0x8000) << 16 : frame.f->bits == 24 ? old | 0x80000000 : old;
        if (date && (dest >> 31) != uint32_t(datm)) return;

        const double e = 1.0 / 4096;                    // so that a plane that is a hair below a whole number does not lose 1
        int r = int(clampedTo(int(v[AR] + e))), g = int(clampedTo(int(v[AG] + e))), b = int(clampedTo(int(v[AB] + e))), a = int(clampedTo(int(v[AA] + e)));
        if (textured) {
            double u = v[AS], w = v[AT];
            if (!fst) { double q = v[AQ] != 0 ? 1 / v[AQ] : 1e30; u *= q * t.width; w *= q * t.height; }
            auto fixed = [](double c) { return int(std::floor(std::min(std::max(c, -1e7), 1e7) * 16 + 1.0 / 1024)); };
            uint32_t c = t.sample(fixed(u), fixed(w), linear);
            int tr = c & 255, tg = c >> 8 & 255, tb = c >> 16 & 255, ta = c >> 24;
            if (tfx == 1) { r = tr; g = tg; b = tb; if (tcc) a = ta; }
            else {
                int add = tfx >= 2 ? a : 0;
                r = int(clampedTo((tr * r >> 7) + add)); g = int(clampedTo((tg * g >> 7) + add)); b = int(clampedTo((tb * b >> 7) + add));
                if (tcc) a = tfx == 0 ? int(clampedTo(ta * a >> 7)) : tfx == 2 ? int(clampedTo(ta + a)) : ta;
            }
        }
        if (fog) {
            int f = int(clampedTo(int(v[AF] + e))), n = 256 - f;
            r = (r * f + fogr * n) >> 8; g = (g * f + fogg * n) >> 8; b = (b * f + fogb * n) >> 8;
        }
        uint32_t hold = keep;
        bool zw = zwrite;
        if (ate && !alphaPasses(a)) {
            if (afail == 0) return;
            if (afail == 2) hold = ~0u;                                     // depth only
            else { zw = false; if (afail == 3 && frame.f->bits == 32) hold |= 0xFF000000; }      // colour only; without alpha where the frame buffer has 32 bits
        }
        if (zw) store(m, *z.f, zat, depth);
        if (hold == ~0u) return;
        if (blend && !(pabe && a < 128)) {
            int dr = dest & 255, dg = dest >> 8 & 255, db = dest >> 16 & 255, c = bc == 0 ? a : bc == 1 ? int(dest >> 24) : fix;
            auto mix = [&](int s, int d) {
                int A = ba == 0 ? s : ba == 1 ? d : 0, B = bb == 0 ? s : bb == 1 ? d : 0, D = bd == 0 ? s : bd == 1 ? d : 0;
                return ((A - B) * c >> 7) + D;
            };
            r = mix(r, dr); g = mix(g, dg); b = mix(b, db);
        }
        if (dither) { int d = dm[y & 3][x & 3]; r += d; g += d; b += d; }
        uint32_t out = clamp ? clampedTo(r) | clampedTo(g) << 8 | clampedTo(b) << 16 : uint32_t(r & 255) | uint32_t(g & 255) << 8 | uint32_t(b & 255) << 16;
        out |= uint32_t(a) << 24 | fba;
        if (hold & ~keepAll) out = (out & ~hold) | (dest & hold);
        if (half) out = (out >> 3 & 0x1F) | (out >> 6 & 0x3E0) | (out >> 9 & 0x7C00) | (out >> 16 & 0x8000);
        store(m, *frame.f, at, out);
    }

    // The pixels from..to of a row; `v` are the values at `from`, `d` what they grow by
    void span(int y, int from, int to, double *v, const double *d)
    {
        if ((y & 1) == skip) return;
        uint32_t frow = frame.row(y), zrow = z.row(y);
        for (int x = from; x <= to; x++) {
            pixel(frow, zrow, x, y, v);
            for (int i = 0; i < ATTRIBUTES; i++) v[i] += d[i];
        }
    }

    static void values(const Vertex &p, double *v)
    {
        v[AZ] = p.z; v[AR] = p.r; v[AG] = p.g; v[AB] = p.b; v[AA] = p.a; v[AF] = p.fog; v[AS] = p.s; v[AT] = p.t; v[AQ] = p.q;
    }
    static void sameColour(const Vertex &from, Vertex &to) { to.r = from.r; to.g = from.g; to.b = from.b; to.a = from.a; }

    void triangle(Vertex a, Vertex b, Vertex c)
    {
        if (!gouraud) { sameColour(c, a); sameColour(c, b); }
        auto sixteenth = [](float f) { return int64_t(std::lrint(f * 16)); };
        int64_t X[3] = {sixteenth(a.x), sixteenth(b.x), sixteenth(c.x)}, Y[3] = {sixteenth(a.y), sixteenth(b.y), sixteenth(c.y)};
        int64_t det = (X[1] - X[0]) * (Y[2] - Y[0]) - (Y[1] - Y[0]) * (X[2] - X[0]);
        if (!det) return;
        if (det < 0) { std::swap(b, c); std::swap(X[1], X[2]); std::swap(Y[1], Y[2]); det = -det; }
        int left = std::max<int64_t>(x0, (std::min({X[0], X[1], X[2]}) + 15) >> 4), right = std::min<int64_t>(x1, std::max({X[0], X[1], X[2]}) >> 4);
        int top = std::max<int64_t>(y0, (std::min({Y[0], Y[1], Y[2]}) + 15) >> 4), bottom = std::min<int64_t>(y1, std::max({Y[0], Y[1], Y[2]}) >> 4);
        if (left > right || top > bottom) return;

        // Inside is where c + m * x >= 0 for all three edges; c gets 1 less for edges that are neither at the top nor at the left, whose own pixels belong to the neighbour
        int64_t e[3], step[3], m16[3];
        for (int i = 0; i < 3; i++) {
            int j = (i + 1) % 3;
            int64_t dx = X[j] - X[i], dy = Y[j] - Y[i];
            e[i] = dx * (top * 16 - Y[i]) + dy * X[i] - (dy < 0 || (dy == 0 && dx > 0) ? 0 : 1);
            step[i] = dx * 16; m16[i] = -dy * 16;
        }
        double p[3][ATTRIBUTES], gx[ATTRIBUTES], gy[ATTRIBUTES], v[ATTRIBUTES];
        values(a, p[0]); values(b, p[1]); values(c, p[2]);
        double s = 16.0 / double(det), ax = double(X[1] - X[0]) * s, ay = double(Y[1] - Y[0]) * s, bx = double(X[2] - X[0]) * s, by = double(Y[2] - Y[0]) * s;
        for (int i = 0; i < ATTRIBUTES; i++) {
            double d1 = p[1][i] - p[0][i], d2 = p[2][i] - p[0][i];
            gx[i] = d1 * by - d2 * ay; gy[i] = d2 * ax - d1 * bx;
        }
        double ox = double(X[0]) / 16, oy = double(Y[0]) / 16;
        for (int y = top; y <= bottom; y++) {
            int64_t from = left, to = right;
            for (int i = 0; i < 3; i++) {
                int64_t k = m16[i], n = e[i];
                if (k > 0) { if (n + k * from < 0) from = (-n + k - 1) / k; }
                else if (k < 0) { if (n + k * to < 0) to = n < 0 ? -1 : n / -k; }
                else if (n < 0) to = -1;
                e[i] += step[i];
            }
            if (from > to) continue;
            for (int i = 0; i < ATTRIBUTES; i++) v[i] = p[0][i] + gx[i] * (double(from) - ox) + gy[i] * (y - oy);
            span(y, int(from), int(to), v, gx);
        }
    }

    void sprite(Vertex a, Vertex b)                     // depth, colour, fog and Q of the second corner
    {
        if (a.x == b.x || a.y == b.y) return;
        double p[ATTRIBUTES], v[ATTRIBUTES], d[ATTRIBUTES] = {};
        values(b, p);
        d[AS] = (double(b.s) - a.s) / (double(b.x) - a.x);
        double dt = (double(b.t) - a.t) / (double(b.y) - a.y);
        int left = std::max(x0, int(std::ceil(std::min(a.x, b.x)))), right = std::min(x1, int(std::ceil(std::max(a.x, b.x))) - 1);
        int top = std::max(y0, int(std::ceil(std::min(a.y, b.y)))), bottom = std::min(y1, int(std::ceil(std::max(a.y, b.y))) - 1);
        for (int y = top; y <= bottom && left <= right; y++) {
            memcpy(v, p, sizeof v);
            v[AS] = a.s + d[AS] * (double(left) - a.x);
            v[AT] = a.t + dt * (double(y) - a.y);
            span(y, left, right, v, d);
        }
    }

    void dot(int x, int y, const double *v)
    {
        if (x >= x0 && x <= x1 && y >= y0 && y <= y1 && (y & 1) != skip) pixel(frame.row(y), z.row(y), x, y, v);
    }
    void point(const Vertex &a)
    {
        double v[ATTRIBUTES];
        values(a, v);
        dot(int(std::floor(a.x + 0.5f)), int(std::floor(a.y + 0.5f)), v);
    }
    void line(Vertex a, const Vertex &b)
    {
        if (!gouraud) sameColour(b, a);
        double p[2][ATTRIBUTES], v[ATTRIBUTES];
        values(a, p[0]); values(b, p[1]);
        double dx = double(b.x) - a.x, dy = double(b.y) - a.y;
        bool flat = std::fabs(dx) >= std::fabs(dy);
        double start = flat ? a.x : a.y, length = flat ? dx : dy;
        int from = int(std::floor(start + 0.5)), to = int(std::floor(start + length + 0.5)), way = to > from ? 1 : -1;
        for (int i = from; i != to; i += way) {
            double part = std::min(std::max((i - start) / length, 0.0), 1.0);
            for (int k = 0; k < ATTRIBUTES; k++) v[k] = p[0][k] + (p[1][k] - p[0][k]) * part;
            int other = int(std::floor((flat ? a.y + dy * part : a.x + dx * part) + 0.5));
            dot(flat ? i : other, flat ? other : i, v);
        }
    }
};

const int needs[8] = {1, 2, 2, 3, 3, 3, 2, 0};          // vertices of point, line, line strip, triangle, strip, fan, sprite

// PRIM gives the type; its other bits count only when PRMODECONT says so, else those of PRMODE
uint32_t drawingMode(const Gs &g) { return uint32_t((g.reg[PRIM] & 7) | ((field(g.reg[PRMODECONT], 0, 1) ? g.reg[PRIM] : g.reg[PRMODE]) & 0x7F8)); }

float number(uint32_t b)                                // the chip knows neither infinity nor NaN nor denormals
{
    if ((b & 0x7F800000) == 0x7F800000) b = (b & 0x80000000) | 0x7F7FFFFF;
    if (!(b & 0x7F800000)) b = 0;
    float f; memcpy(&f, &b, 4); return f;
}

void vertex(Gs &g, uint64_t xyz, bool withFog, bool kick)
{
    uint32_t mode = drawingMode(g);
    int type = mode & 7, need = needs[type];
    if (!need) { g.say("PRIM type 7"); return; }
    uint64_t offset = g.reg[XYOFFSET_1 + field(mode, 9, 1)], colour = g.reg[RGBAQ];
    if (withFog) g.reg[FOG] = xyz >> 56 << 56;
    Vertex v;
    v.x = float(int(field(xyz, 0, 16)) - int(field(offset, 0, 16))) / 16; v.y = float(int(field(xyz, 16, 16)) - int(field(offset, 32, 16))) / 16;
    v.z = withFog ? field(xyz, 32, 24) : uint32_t(xyz >> 32);
    v.r = uint8_t(colour); v.g = uint8_t(colour >> 8); v.b = uint8_t(colour >> 16); v.a = uint8_t(colour >> 24);
    v.fog = uint8_t(g.reg[FOG] >> 56);
    if (field(mode, 8, 1)) { v.s = float(field(g.reg[UV], 0, 14)) / 16; v.t = float(field(g.reg[UV], 16, 14)) / 16; v.q = 1; }
    else { v.s = g.stq[0]; v.t = g.stq[1]; v.q = g.stq[2]; }

    Vertex *q = g.queue;
    if (g.queued == need) {                             // a strip goes on with its last vertices, a fan with its first and its last
        if (type == 5) q[1] = q[2];
        else { q[0] = q[1]; q[1] = q[2]; }
        g.queued--;
    }
    q[g.queued++] = v;
    if (g.queued < need) return;
    if (type == 0 || type == 1 || type == 3 || type == 6) g.queued = 0;
    if (!kick) return;

    if (need == 3) g.triangles++;
    else if (type == 6) g.sprites++;
    else if (type) g.lines++;
    if (g.primitive) g.primitive(q, need);
    if (!g.draws) return;
    Draw d(g, mode);
    if (need == 3) d.triangle(q[0], q[1], q[2]);
    else if (type == 6) {
        Vertex a = q[0], b = q[1];
        if (d.textured && !d.fst) {                     // both corners are divided by the second one's Q; then it is a plain picture
            float w = b.q != 0 ? 1 / b.q : 1;
            a.s *= w * float(d.t.width); b.s *= w * float(d.t.width); a.t *= w * float(d.t.height); b.t *= w * float(d.t.height);
            d.fst = true;
        }
        d.sprite(a, b);
    } else if (type) d.line(q[0], q[1]);
    else d.point(q[0]);
}

// ---------------------------------------------------------------- transfers
std::string hex(const char *what, uint64_t v) { char s[96]; snprintf(s, sizeof s, "%s 0x%llX", what, (unsigned long long)v); return s; }

void checkFormat(Gs &g, const char *what, int psm) { if (!format(psm)) g.say(hex(what, uint64_t(psm))); }

void localToLocal(Gs &g)
{
    uint64_t b = g.reg[BITBLTBUF], p = g.reg[TRXPOS], s = g.reg[TRXREG];
    Buffer from(field(b, 0, 14), field(b, 16, 6), int(field(b, 24, 6))), to(field(b, 32, 14), field(b, 48, 6), int(field(b, 56, 6)));
    int w = int(field(s, 0, 12)), h = int(field(s, 32, 12)), sx = int(field(p, 0, 11)), sy = int(field(p, 16, 11)), dx = int(field(p, 32, 11)), dy = int(field(p, 48, 11));
    bool up = field(p, 59, 1), back = field(p, 60, 1);  // the order counts when the two overlap
    if (g.copied) { const int r[4] = {sx, sy, w, h}; g.copied(r); }
    if (!g.draws) return;
    checkFormat(g, "transfer from format", int(field(b, 24, 6)));
    if (from.f->bits != to.f->bits) g.say("local to local between formats of different size");
    uint8_t *m = g.memory.data();
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) {
            int x = back ? w - 1 - i : i, y = up ? h - 1 - j : j;
            to.put(m, (dx + x) & 2047, (dy + y) & 2047, from.get(m, (sx + x) & 2047, (sy + y) & 2047));
        }
}

void paletteFor(Gs &g, uint64_t tex0)                   // CLD: when a write to TEX0 fills the palette memory
{
    if (!indexBits(int(field(tex0, 20, 6)))) return;
    Extra &e = extra(g);
    uint32_t cbp = field(tex0, 37, 14), cld = field(tex0, 61, 3);
    if (cld == 0 || cld > 5) return;
    if (cld >= 4 && e.cbp[cld - 4] == cbp) return;
    if (cld >= 2) e.cbp[cld & 1] = cbp;
    checkFormat(g, "palette format", int(field(tex0, 51, 4)));
    loadPalette(g.memory.data(), tex0, g.reg[TEXCLUT], e.clut);
}

// The first write, or the first after somebody has put 4 MB of his own into `memory`
void prepare(Gs &g)
{
    g.memory.resize(SIZE + sizeof(Extra));
    Extra &e = extra(g);
    memset(&e, 0, sizeof e);
    e.cbp[0] = e.cbp[1] = ~0u;
    if (!g.reg[PRMODECONT] && !g.reg[COLCLAMP]) g.reg[PRMODECONT] = g.reg[COLCLAMP] = 1;         // as the library's set-up of the chip leaves them
    for (int c = 0; c < 2; c++)
        if (indexBits(int(field(g.reg[TEX0_1 + c], 20, 6)))) loadPalette(g.memory.data(), g.reg[TEX0_1 + c], g.reg[TEXCLUT], e.clut);
}
}  // namespace

void Gs::say(const std::string &what)
{
    if (std::find(unknown.begin(), unknown.end(), what) == unknown.end()) unknown.push_back(what);
}

void Gs::write(int address, uint64_t value)
{
    if (memory.size() < SIZE + sizeof(Extra)) prepare(*this);
    if (address < 0 || address >= 0x80) { say(hex("register", uint64_t(address))); return; }
    if (address != HWREG) reg[address] = value;
    changes++;
    switch (address) {
    case PRIM: queued = 0; if (value & 0x80) say("AA1 (edges are not smoothed)"); break;
    case PRMODE: if (value & 0x80) say("AA1 (edges are not smoothed)"); break;
    case RGBAQ: stq[2] = number(uint32_t(value >> 32)); break;
    case ST: stq[0] = number(uint32_t(value)); stq[1] = number(uint32_t(value >> 32)); break;
    case XYZF2: vertex(*this, value, true, true); break;
    case XYZ2: vertex(*this, value, false, true); break;
    case XYZF3: vertex(*this, value, true, false); break;
    case XYZ3: vertex(*this, value, false, false); break;
    case TEX0_1: case TEX0_2: checkFormat(*this, "texture format", int(field(value, 20, 6))); paletteFor(*this, value); break;
    case TEX2_1: case TEX2_2: {                         // the format and the palette of TEX0, without the rest
        const uint64_t part = 0x3Full << 20 | ~0ull << 37;
        uint64_t &t = reg[TEX0_1 + address - TEX2_1];
        t = (t & ~part) | (value & part);
        checkFormat(*this, "texture format", int(field(t, 20, 6)));
        paletteFor(*this, t);
        break;
    }
    case TEX1_1: case TEX1_2: if (field(value, 2, 3)) say("mip levels (level 0 is used)"); break;
    case SCANMSK: if ((value & 3) == 1) say("SCANMSK 1 (reserved)"); break;
    case FRAME_1: case FRAME_2:
        if (const Format *f = format(int(field(value, 24, 6))); !f || f->bits < 16) say(hex("frame buffer format", field(value, 24, 6)));
        break;
    case ZBUF_1: case ZBUF_2: checkFormat(*this, "depth format", int(0x30 | field(value, 24, 4))); break;
    case BITBLTBUF: checkFormat(*this, "transfer to format", int(field(value, 56, 6))); break;
    case TRXDIR:
        transferX = transferY = 0; rest.clear();
        if ((value & 3) == 0) uploads++;
        else if ((value & 3) == 1) say("transfer from local memory to the host");
        else if ((value & 3) == 2) localToLocal(*this);
        break;
    case HWREG: image(reinterpret_cast<const uint8_t *>(&value), 8); break;
    case UV: case CLAMP_1: case CLAMP_2: case FOG: case 0x0E: case NOP: case XYOFFSET_1: case XYOFFSET_2: case PRMODECONT: case TEXCLUT: case MIPTBP1_1: case 0x35: case 0x36:
    case 0x37: case TEXA: case FOGCOL: case TEXFLUSH: case SCISSOR_1: case SCISSOR_2: case ALPHA_1: case ALPHA_2: case DIMX: case DTHE: case COLCLAMP: case TEST_1: case TEST_2: case PABE:
    case FBA_1: case FBA_2: case TRXPOS: case TRXREG: case SIGNAL: case FINISH: case LABEL: break;
    default: say(hex("register", uint64_t(address)));
    }
}

void Gs::image(const uint8_t *data, size_t bytes)
{
    if (memory.size() < SIZE + sizeof(Extra)) prepare(*this);
    if (reg[TRXDIR] & 3) { say("picture data without a transfer to local memory"); return; }
    uint64_t b = reg[BITBLTBUF], p = reg[TRXPOS], s = reg[TRXREG];
    Buffer to(field(b, 32, 14), field(b, 48, 6), int(field(b, 56, 6)));
    uint32_t w = field(s, 0, 12), h = field(s, 32, 12), dx = field(p, 32, 11), dy = field(p, 48, 11);
    uint8_t *m = memory.data();
    auto put = [&](uint32_t v) {                        // the next pixel; what comes behind the last one is filling and dropped
        if (!w || transferY >= h) return;
        to.put(m, int((dx + transferX) & 2047), int((dy + transferY) & 2047), v);
        if (++transferX == w) { transferX = 0; transferY++; }
    };
    if (to.f->bits == 4) {
        for (size_t i = 0; i < bytes; i++) { put(data[i] & 15); put(data[i] >> 4); }
        return;
    }
    size_t each = size_t(to.f->bits / 8);
    auto pixel = [&](const uint8_t *d) { uint32_t v = 0; memcpy(&v, d, each); put(v); };
    while (!rest.empty() && bytes) {                    // a pixel that began in the last piece
        rest.push_back(*data++); bytes--;
        if (rest.size() == each) { pixel(rest.data()); rest.clear(); }
    }
    for (; bytes >= each; data += each, bytes -= each) pixel(data);
    rest.insert(rest.end(), data, data + bytes);
}

size_t Gs::gif(const uint8_t *data, size_t quadwords)
{
    if (memory.size() < SIZE + sizeof(Extra)) prepare(*this);
    size_t at = 0;
    while (at < quadwords) {
        uint64_t tag, regs;
        memcpy(&tag, data + at * 16, 8); memcpy(&regs, data + at * 16 + 8, 8);
        at++;
        size_t loops = field(tag, 0, 15), count = field(tag, 60, 4) ? field(tag, 60, 4) : 16, left = quadwords - at;
        int mode = int(field(tag, 58, 2));
        if (loops && mode == 0) {
            if (field(tag, 46, 1)) write(PRIM, field(tag, 47, 11));
            uint32_t q = 0x3F800000;                    // the Q that ST has brought, for the next RGBAQ; every tag begins with 1
            size_t n = loops * count;
            if (n > left) { say("a GIF packet that ends inside its tag's data"); n = left; }
            size_t which = 0;
            for (size_t i = 0; i < n; i++, at++) {
                uint64_t lo, hi;
                memcpy(&lo, data + at * 16, 8); memcpy(&hi, data + at * 16 + 8, 8);
                int r = int(regs >> which * 4 & 15);
                if (++which == count) which = 0;
                switch (r) {
                case PRIM: write(PRIM, lo & 0x7FF); break;
                // a vertex has these three: without the way through write()
                case RGBAQ: reg[RGBAQ] = (lo & 0xFF) | (lo >> 32 & 0xFF) << 8 | (hi & 0xFF) << 16 | (hi >> 32 & 0xFF) << 24 | uint64_t(q) << 32; stq[2] = number(q); break;
                case ST: q = uint32_t(hi); reg[ST] = lo; stq[0] = number(uint32_t(lo)); stq[1] = number(uint32_t(lo >> 32)); break;
                case UV: write(UV, (lo & 0x3FFF) | (lo >> 32 & 0x3FFF) << 16); break;
                case XYZF2: case XYZ2: {
                    uint64_t xy = (lo & 0xFFFF) | (lo >> 32 & 0xFFFF) << 16;
                    int to = hi >> 47 & 1 ? r + XYZF3 - XYZF2 : r;           // the ADC bit: the vertex counts, but nothing is drawn
                    reg[to] = r == XYZF2 ? xy | (hi >> 4 & 0xFFFFFF) << 32 | (hi >> 36 & 0xFF) << 56 : xy | hi << 32;
                    vertex(*this, reg[to], r == XYZF2, to == r);
                    break;
                }
                case FOG: write(FOG, (hi >> 36 & 0xFF) << 56); break;
                case 0x0E: write(int(hi & 0xFF), lo); break;
                case NOP: break;
                case 0x0B: say("GIF register 0xB"); break;
                default: write(r, lo);                  // TEX0, CLAMP, XYZF3, XYZ3: the lower half as it is
                }
            }
        } else if (loops && mode == 1) {                // two registers in a quadword, filled up at the end
            size_t n = loops * count, need = (n + 1) / 2;
            if (need > left) { say("a GIF packet that ends inside its tag's data"); need = left; n = left * 2; }
            for (size_t i = 0; i < n; i++) {
                uint64_t v;
                memcpy(&v, data + at * 16 + i * 8, 8);
                int r = int(regs >> i % count * 4 & 15);
                if (r < 0x0E && r != 0x0B) write(r, v);
            }
            at += need;
        } else if (loops) {
            size_t n = loops;
            if (n > left) { say("a GIF packet that ends inside its tag's data"); n = left; }
            image(data + at * 16, n * 16);
            at += n;
        }
        if (field(tag, 15, 1)) break;
    }
    return at;
}

// What a television shows: alpha is 255 everywhere, so that the picture can be looked at as a PNG. For the alpha in the buffer use texture() with a TEX0 that points to it.
std::vector<uint8_t> Gs::picture(int fbp, int fbw, int psm, int width, int height) const
{
    std::vector<uint8_t> out(size_t(width) * size_t(height) * 4);
    Buffer b(uint32_t(fbp) * 32, uint32_t(fbw), psm);
    uint8_t *o = out.data();
    for (int y = 0; y < height; y++)
        for (int x = 0; x < width; x++, o += 4) {
            uint32_t v = b.get(memory.data(), x, y);
            if (b.f->unit == 1) v = from16(v);
            o[0] = uint8_t(v); o[1] = uint8_t(v >> 8); o[2] = uint8_t(v >> 16); o[3] = 255;
        }
    return out;
}

// Alpha as the chip has it: 0x80 is 1.0. The palette is the one in the palette memory when this TEX0 is in force (what a drawing would use now), else it is read from local memory.
std::vector<uint8_t> Gs::texture(uint64_t tex0, uint64_t texa, int &width, int &height, int wide, int high) const
{
    uint16_t own[512] = {};
    const uint16_t *clut = own;
    if (memory.size() >= SIZE + sizeof(Extra) && (tex0 == reg[TEX0_1] || tex0 == reg[TEX0_2])) clut = reinterpret_cast<const Extra *>(memory.data() + SIZE)->clut;
    else loadPalette(memory.data(), tex0, reg[TEXCLUT], own);
    Texture t(memory.data(), tex0, texa, clut);
    width = t.width; height = t.height;
    wide = std::min(wide, width); high = std::min(high, height);
    std::vector<uint8_t> out(size_t(wide) * size_t(high) * 4);
    uint8_t *o = out.data();
    // Not with texel(): a level begins with a hundred textures in one picture, which was seen as a jerk
    const Format &f = *t.b.f;
    uint32_t palette[256];
    for (uint32_t i = 0; t.index && i < 1u << t.index; i++) palette[i] = t.colour(i);
    for (int y = 0; y < high; y++) {
        const uint32_t row = t.b.row(y);
        for (int x = 0; x < wide; x++, o += 4) {
            const uint32_t v = load(t.m, f, t.b.at(row, x, y)), c = t.index ? palette[v] : t.colour(v);
            o[0] = uint8_t(c); o[1] = uint8_t(c >> 8); o[2] = uint8_t(c >> 16); o[3] = uint8_t(c >> 24);
        }
    }
    return out;
}

bool png(const char *file, const std::vector<uint8_t> &rgba, int width, int height)
{
    if (width <= 0 || height <= 0 || rgba.size() < size_t(width) * size_t(height) * 4) return false;
    size_t line = size_t(width) * 4;
    std::vector<uint8_t> raw((line + 1) * size_t(height));                  // every row with a filter byte before it: 0, none
    for (size_t y = 0; y < size_t(height); y++) memcpy(&raw[y * (line + 1) + 1], &rgba[y * line], line);
    uLongf size = compressBound(raw.size());
    std::vector<uint8_t> packed(size);
    if (compress2(packed.data(), &size, raw.data(), raw.size(), 6) != Z_OK) return false;
    FILE *f = fopen(file, "wb");
    if (!f) return false;
    auto big = [](uint8_t *p, uint32_t v) { p[0] = uint8_t(v >> 24); p[1] = uint8_t(v >> 16); p[2] = uint8_t(v >> 8); p[3] = uint8_t(v); };
    bool good = fwrite("\x89PNG\r\n\x1A\n", 8, 1, f) == 1;
    auto chunk = [&](const char *name, const uint8_t *d, size_t n) {
        uint8_t head[8], tail[4];
        big(head, uint32_t(n)); memcpy(head + 4, name, 4);
        uLong sum = crc32(0, head + 4, 4);
        if (n) sum = crc32(sum, d, uInt(n));
        big(tail, uint32_t(sum));
        good = good && fwrite(head, 8, 1, f) == 1 && (!n || fwrite(d, n, 1, f) == 1) && fwrite(tail, 4, 1, f) == 1;
    };
    uint8_t header[13] = {};
    big(header, uint32_t(width)); big(header + 4, uint32_t(height));
    header[8] = 8; header[9] = 6;                       // 8 bits, RGBA
    chunk("IHDR", header, 13); chunk("IDAT", packed.data(), size); chunk("IEND", nullptr, 0);
    return fclose(f) == 0 && good;
}

}  // namespace ps2
