// The PS2's drawing hardware as a reference picture: it carries out a drawing list of the game (DMA chain, VIF1, VU1, GIF, GS) and leaves a picture in memory. Slow and exact as far as the
// game needs it. Not part of the port itself, which has a renderer of its own: this shows what that has to look like, with lists from the original (port/ee) and from the port.
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace ps2 {

// ---------------------------------------------------------------- the graphics chip (gs.cpp)
struct Vertex {                 // as it leaves the GIF, before the rasterizer
    float x, y;                 // in pixels of the frame buffer: XYZ2 minus XYOFFSET
    uint32_t z;
    float s, t, q;              // ST and Q; with FST set: u and v in texels, q = 1
    uint8_t r, g, b, a;
    uint8_t fog;
};
struct Gs {
    std::vector<uint8_t> memory = std::vector<uint8_t>(4 << 20);   // 4 MB, in the chip's own arrangement of pages and blocks
    uint64_t reg[0x80] = {};    // the last value of every register (A+D addresses)
    uint64_t changes = 0;       // goes up with every register but those of a single vertex: as long as it stays, the next triangle is drawn like the last
    long triangles = 0, sprites = 0, lines = 0, uploads = 0;
    std::vector<std::string> unknown;       // what was asked for and is not there, each once

    void write(int address, uint64_t value);                // a register; XYZ2/XYZF2 and so on push a vertex and may draw
    void image(const uint8_t *data, size_t bytes);          // HWREG: the data of the transfer that BITBLTBUF, TRXPOS, TRXREG and TRXDIR have set up
    // One GIF packet (tags and data, any number of tags until EOP or the end); returns the quadwords used
    size_t gif(const uint8_t *data, size_t quadwords);
    // The picture of a frame buffer: base in pages of 2048 words (FRAME.FBP), width in units of 64 pixels, format as in FRAME.PSM; RGBA, rows from the top
    std::vector<uint8_t> picture(int fbp, int fbw, int psm, int width, int height) const;
    // A texture as RGBA, decoded the way TEX0 (with its palette) and TEXA say. `width` and `height` are what TEX0 says; no more than `wide` by `high` of it is decoded and given
    std::vector<uint8_t> texture(uint64_t tex0, uint64_t texa, int &width, int &height, int wide = 1024, int high = 1024) const;
    // For a renderer: called for every triangle/line/sprite before it is drawn here, with the registers in `reg`
    std::function<void(const Vertex *v, int count)> primitive;
    std::function<void(const int *rectangle)> copied;       // for a renderer: a copy inside the memory (x, y, width, height of where it comes from), instead of it when `draws` is off
    bool draws = true;                      // off: triangles, lines and sprites only go to `primitive`, and nothing is drawn here

    // the vertices waiting, and the state of the GIF and the transfer
    Vertex queue[3] = {};
    int queued = 0;
    float stq[3] = {0, 0, 1};
    uint32_t transferX = 0, transferY = 0;
    std::vector<uint8_t> rest;
    void say(const std::string &what);
};
bool png(const char *file, const std::vector<uint8_t> &rgba, int width, int height);     // with zlib, which macOS has

// ---------------------------------------------------------------- the vector unit 1 (vu1.cpp)
struct Vu1 {
    uint8_t code[16384] = {}, data[16384] = {};     // micro memory and VU memory
    float vf[32][4] = {};       // x y z w; vf0 = 0 0 0 1
    uint16_t vi[16] = {};
    float acc[4] = {}, q = 0, p = 0, i = 0;
    uint32_t r = 0, mac = 0, status = 0, clip = 0;
    uint16_t top = 0, itop = 0;                     // what XTOP and XITOP give
    uint64_t cycles = 0;
    std::string error;                              // why the last run stopped, empty when all is well
    std::function<void(uint32_t address)> kick;     // XGKICK: a GIF packet in `data` at this quadword address (it may run over the end and go on at 0)

    // Runs from instruction `start` (in units of 8 bytes) until the E bit; `start` of -1 goes on behind where it stopped last (MSCNT)
    void run(int start);
    uint32_t pc = 0;
};

// ---------------------------------------------------------------- the way there (chain.cpp)
struct Chain {
    Gs &gs;
    Vu1 &vu;
    std::function<bool(Vu1 &vu, int start)> native;             // may carry a program out itself (port/render/programs.h); false: it did not
    std::function<const uint8_t *(uint32_t address)> memory;    // 16 bytes and more at an address of a DMA tag
    std::vector<std::string> unknown;
    long tags = 0, unpacks = 0, runs = 0, directs = 0;

    Chain(Gs &g, Vu1 &v) : gs(g), vu(v) {}
    // A source chain (the tag's id: REFE CNT NEXT REF REFS CALL RET END) to VIF1. With `tte` the upper half of every tag goes to the VIF, too, as the game has it (chcr bit 6).
    void vif1(uint32_t tag, bool tte = true);
    // The same to the GIF, without the VIF (textures)
    void gifChain(uint32_t tag);
    // Any number of packets one after the other
    void gifData(const uint8_t *data, size_t quadwords);
    // Lets the program run that was started last. The VIF goes on while a program runs, and the game counts on it: the texture coordinates of a piece come behind the code that starts its
    // program. So a program takes TOP and ITOP when it is started, but runs only when something waits for it: the next program, FLUSH, DIRECT, new code, or the end of the list.
    void finish();
    // The words that a chain brings to VIF1, without carrying them out: for comparing two lists
    std::vector<uint32_t> flat(uint32_t tag, bool tte = true);
    void words(const uint32_t *w, size_t count);                // to VIF1, a stream: a code's data may come with the next call

    // VIF1's registers
    uint32_t cycle = 0x0101, mode = 0, mask = 0, row[4] = {}, col[4] = {}, base = 0, offset = 0, tops = 0, top = 0, itops = 0, itop = 0, mark = 0;
    bool dbf = false;
    int started = -2;                                           // the program that waits to run (-1: go on with the last), -2: none
    std::vector<uint32_t> waiting;                              // the code whose data is not complete yet
};

}  // namespace ps2
