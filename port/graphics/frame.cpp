#include "frame.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace ps2 {

Frame::Frame(std::function<uint8_t *(uint32_t)> m) : memory(std::move(m))
{
    chain.memory = memory;
    vu.kick = [this](uint32_t address) {
        std::vector<uint8_t> twice(vu.data, vu.data + sizeof vu.data);      // the packet may run over the end of the VU's memory
        twice.insert(twice.end(), vu.data, vu.data + sizeof vu.data);
        gs.gif(&twice[address % 1024 * 16], 1024);
    };
}

void Frame::sent(int channel, uint32_t address, int quadwords)
{
    if (quadwords)
        chain.gifData(memory(address), size_t(quadwords));
    else if (channel == 1)
        chain.vif1(address);
    else if (channel == 2)
        chain.gifChain(address);
}

template <class T> static T get(const uint8_t *p) { T v; memcpy(&v, p, sizeof v); return v; }
template <class T> static void put(uint8_t *p, T v) { memcpy(p, &v, sizeof v); }

void Frame::draw(const std::vector<Record> &records, const uint8_t *vuMemory, uint16_t place)
{
    // not through a list: the camera's height, constants, the light that all colours start from
    for (size_t q : {0x3F6u, 0x3FCu, 0x3FDu})
        memcpy(vu.data + q * 16, vuMemory + q * 16, 16);
    memcpy(vu.data + 0x3FAC, vuMemory + 0x3FAC, 4);
    memcpy(vu.data + 0x3FB4, vuMemory + 0x3FB4, 8);
    uint32_t loaded = 0;
    int number = -1;
    for (const Record &r : records) {                   // the memory for textures is used from its start for every one
        if (++number < from || number > to)
            continue;
        const long before = gs.triangles + gs.sprites + gs.lines;
        const uint8_t *t = r.texture ? memory(r.texture) : nullptr;
        if (t) {
            const uint16_t kind = get<uint16_t>(t + 8);
            const uint64_t width = get<uint32_t>(t + 12);
            if (loaded != r.texture) {
                if (const uint32_t data = get<uint32_t>(t + 20)) {          // unpacked: a chain
                    put<uint16_t>(memory(data) + 0x24, place);
                    put<uint16_t>(memory(data) + 0x484, uint16_t(place + 4));
                    chain.gifChain(data);
                } else {
                    uint8_t *table = memory(get<uint32_t>(t + 16));
                    put<uint16_t>(table + 0x14, place);
                    if (kind & 4)
                        put<uint16_t>(table + 0x474, uint16_t(place + 4));
                    else if (kind & 0x2000)
                        put<uint16_t>(table + 0xB4, uint16_t(place + 4));
                    chain.gifData(table, get<uint16_t>(t + 6));
                }
                loaded = r.texture;
            }
            uint8_t *packet = memory(r.tag);
            uint64_t tex0 = uint64_t(place + 4) | width << 14 | uint64_t(place) << 37 | 1ull << 62;
            if (r.flags & 4) {
                put(packet + 64, get<uint64_t>(packet + 64) | uint64_t(place) << 32);
                tex0 = place | width << 14;
            } else if (r.flags & 0x10) {
                const uint32_t page = ((place + 31u) & ~31u) >> 5;
                put(packet + 64, uint16_t(page));
                tex0 = uint64_t(page) << 5 | width << 14;
            }
            put(packet + 48, tex0);
        }
        chain.vif1(r.tag);
        if (print)
            printf("%4d list %d packet %07x flags %2x texture %07x %4dx%-4d %ld drawn\n", number, r.list, r.tag, r.flags, r.texture, t ? get<uint16_t>(t) : 0, t ? get<uint16_t>(t + 2) : 0,
                   gs.triangles + gs.sprites + gs.lines - before);
    }
}

std::vector<uint8_t> Frame::texture(uint32_t address)
{
    const uint8_t *t = memory(address);
    const size_t w = get<uint16_t>(t), h = get<uint16_t>(t + 2);
    static Gs own;                              // a chip for this alone
    static Vu1 none;
    Chain way(own, none);
    way.memory = memory;
    const uint16_t kind = get<uint16_t>(t + 8);
    std::vector<uint8_t> packet;
    if (const uint32_t data = get<uint32_t>(t + 20)) {
        put<uint16_t>(memory(data) + 0x24, 0);
        put<uint16_t>(memory(data) + 0x484, 4);
        way.gifChain(data);
    } else if (const uint32_t table = get<uint32_t>(t + 16); table && !(kind & 1)) {
        packet.assign(memory(table), memory(table) + size_t(get<uint16_t>(t + 6)) * 16);
        auto place = [&](size_t at, uint16_t v) { if (at + 2 <= packet.size()) put<uint16_t>(&packet[at], v); };      // some only stand for a picture that is in the chip already
        place(0x14, 0);
        if (kind & 4 || kind & 0x2000)
            place(kind & 4 ? 0x474 : 0xB4, 4);
        way.gifData(packet.data(), packet.size() / 16);
    } else
        return {};
    int width = 0, height = 0;
    const std::vector<uint8_t> all = own.texture(uint64_t(4) | uint64_t(get<uint32_t>(t + 12)) << 14 | 1ull << 62, 0x8000000080ull, width, height);
    std::vector<uint8_t> shown;
    for (size_t y = 0; y < h && y < size_t(height); y++)
        shown.insert(shown.end(), &all[y * size_t(width) * 4], &all[y * size_t(width) * 4] + std::min(w, size_t(width)) * 4);
    return shown;
}

bool Frame::save(const char *file) const
{
    const std::vector<uint8_t> wide = gs.picture(0, 20, 2, 1280, 448);      // in 16 bits, twice as wide as what is shown
    std::vector<uint8_t> shown(640 * 448 * 4);
    for (size_t y = 0; y < 448; y++)
        for (size_t x = 0; x < 640; x++)
            for (size_t c = 0; c < 4; c++)
                shown[(y * 640 + x) * 4 + c] = c == 3 ? 255 : uint8_t((wide[(y * 1280 + 2 * x) * 4 + c] + wide[(y * 1280 + 2 * x + 1) * 4 + c]) / 2);
    return png(file, shown, 640, 448);
}

void Frame::report(const char *name) const
{
    printf("%s: %ld programs run, %ld triangles, %ld sprites, %ld lines, %ld uploads\n", name, chain.runs, gs.triangles, gs.sprites, gs.lines, gs.uploads);
    for (const std::string &s : chain.unknown)
        printf("chain: %s\n", s.c_str());
    for (const std::string &s : gs.unknown)
        printf("chip: %s\n", s.c_str());
}

}  // namespace ps2
