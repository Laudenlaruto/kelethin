// One frame of the game for the reference renderer: the records of its eight lists, wherever the game that made them runs (port/ee or here).
#pragma once
#include "ps2draw.h"

namespace ps2 {

struct Record {                 // _drawRecord of drawaddtolist.cpp, with addresses as the DMA has them
    uint32_t tag, flags, texture;
    int list;
};
struct Frame {
    Gs gs;
    Vu1 vu;
    Chain chain{gs, vu};
    std::function<uint8_t *(uint32_t address)> memory;
    int from = 0, to = 1 << 30;         // draw only these records
    bool print = false;

    explicit Frame(std::function<uint8_t *(uint32_t)> m);
    void sent(int channel, uint32_t address, int quadwords);       // sceDmaSend, or sceDmaSendN with quadwords
    // What the interrupt handler reloadDMA() does. `vuMemory`: 0x1100C000 on the PS2, where the game writes some things itself; `place`: textureBufferStartAddress
    void draw(const std::vector<Record> &records, const uint8_t *vuMemory, uint16_t place);
    std::vector<uint8_t> texture(uint32_t address);                 // a texture as RGBA, empty while it is not unpacked
    bool save(const char *file) const;                              // the frame buffer, as it is shown
    void report(const char *name) const;
};

}  // namespace ps2
