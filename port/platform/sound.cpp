#include "sound.h"
#include "keep.h"
#include "platform.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <vector>

char *iopMemory(uintptr_t address, size_t size);       // system.cpp

namespace {
std::mutex lock;

// ---------------------------------------------------------------- the chip (SPU2), as far as the game uses it: no noise, no voice that bends another's pitch, no swept volumes
const uint32_t SIZE = 2 << 20;                          // addresses are bytes here, as in the library
alignas(16) uint8_t memory[SIZE + 64];

struct Voice {
    uint16_t left, right, pitch, adsr1, adsr2;
    uint32_t start, loop, at;                           // where it begins, where a loop goes back to, the block that plays
    bool loopSet;                                       // the loop address was given and is not taken from the data
    enum { OFF, ATTACK, DECAY, SUSTAIN, RELEASE } phase;
    int level, wait;                                    // of the envelope: 0 to 0x7FFF, samples until its next step
    uint32_t fraction;                                  // place between two samples, 12 bits
    int index;                                          // sample in the block
    int16_t block[28], last[4];                         // the last four samples, for the curve between them
    int before1, before2;
};
struct Core {
    Voice voice[24];
    uint32_t dryLeft = 0xFFFFFF, dryRight = 0xFFFFFF, wetLeft = 0, wetRight = 0, ended = 0;
    int mix = 0xF0F, mainLeft = 0, mainRight = 0, wetVolumeLeft = 0, wetVolumeRight = 0, inLeft = 0x7FFF, inRight = 0x7FFF;
} core[2];

void decode(Voice &v)
{
    static const int f1[5] = {0, 60, 115, 98, 122}, f2[5] = {0, 0, -52, -55, -60};
    const uint8_t *b = memory + (v.at & (SIZE - 16));
    const int shift = b[0] & 15, filter = std::min(b[0] >> 4, 4);
    for (int i = 0; i < 28; i++) {
        const int nibble = b[2 + i / 2] >> (i & 1 ? 4 : 0) & 15;
        int s = int16_t(nibble << 12) >> (shift > 12 ? 9 : shift);
        s = std::clamp(s + ((v.before1 * f1[filter] + v.before2 * f2[filter] + 32) >> 6), -32768, 32767);
        v.before2 = v.before1, v.before1 = s;
        v.block[i] = int16_t(s);
    }
}

void envelope(Voice &v)
{
    if (v.phase == Voice::OFF || --v.wait > 0)
        return;
    int shift, step;
    bool curved, falls;
    switch (v.phase) {
    case Voice::ATTACK: shift = v.adsr1 >> 10 & 31, step = 7 - (v.adsr1 >> 8 & 3), curved = v.adsr1 >> 15, falls = false; break;
    case Voice::DECAY: shift = v.adsr1 >> 4 & 15, step = -8, curved = falls = true; break;
    case Voice::SUSTAIN: shift = v.adsr2 >> 8 & 31, falls = v.adsr2 >> 14 & 1, step = falls ? -8 + (v.adsr2 >> 6 & 3) : 7 - (v.adsr2 >> 6 & 3), curved = v.adsr2 >> 15; break;
    default: shift = v.adsr2 & 31, step = -8, curved = v.adsr2 >> 5 & 1, falls = true; break;
    }
    int cycles = 1 << std::max(0, shift - 11);
    step = step * (1 << std::max(0, 11 - shift));
    if (curved && !falls && v.level > 0x6000)
        cycles *= 4;
    if (curved && falls)
        step = step * v.level >> 15;
    v.level = std::clamp(v.level + step, 0, 0x7FFF);
    v.wait = cycles;
    if (v.phase == Voice::ATTACK && v.level == 0x7FFF)
        v.phase = Voice::DECAY;
    else if (v.phase == Voice::DECAY && v.level <= std::min(((v.adsr1 & 15) + 1) * 0x800, 0x7FFF))
        v.phase = Voice::SUSTAIN;
    else if (v.phase == Voice::RELEASE && !v.level)
        v.phase = Voice::OFF;
}

void begin(Voice &v)
{
    v.at = v.start, v.phase = Voice::ATTACK, v.level = 0, v.wait = 0, v.fraction = 0, v.index = 0, v.before1 = v.before2 = 0;
    memset(v.last, 0, sizeof v.last);
    v.loopSet = false;
    const uint8_t flags = memory[(v.at & (SIZE - 16)) + 1];
    if (flags & 4)
        v.loop = v.at;
    decode(v);
}

// The next sample of a voice
int play(Core &c, int n)
{
    Voice &v = c.voice[n];
    if (v.phase == Voice::OFF)
        return 0;
    // a curve through four samples
    const float t = float(v.fraction) * (1.0f / 4096), a = v.last[0], b = v.last[1], d = v.last[2], e = v.last[3];
    const float s = b + 0.5f * t * (d - a + t * (2 * a - 5 * b + 4 * d - e + t * (3 * (b - d) + e - a)));
    const int out = int(std::clamp(s, -32768.0f, 32767.0f)) * v.level >> 15;
    envelope(v);
    v.fraction += std::min<uint32_t>(v.pitch, 0x3FFF);
    while (v.fraction >= 0x1000) {
        v.fraction -= 0x1000;
        v.last[0] = v.last[1], v.last[1] = v.last[2], v.last[2] = v.last[3], v.last[3] = v.block[v.index];
        if (++v.index < 28)
            continue;
        v.index = 0;
        const uint8_t flags = memory[(v.at & (SIZE - 16)) + 1];
        if (flags & 1) {                                // the last block: back to the loop, or the end
            c.ended |= 1u << n;
            v.at = v.loop;
            if (!(flags & 2)) {
                v.phase = Voice::OFF, v.level = 0;
                return out;
            }
        } else
            v.at = (v.at + 16) & (SIZE - 1);
        if (memory[(v.at & (SIZE - 16)) + 1] & 4 && !v.loopSet)
            v.loop = v.at;
        decode(v);
    }
    return out;
}

int volume(int v) { return int16_t(v << 1); }           // 0x3FFF is full, and it may be negative

// ---------------------------------------------------------------- the reverb of the second core: rooms, halls and echoes. How it calculates is well documented; the settings of each kind
// are in the sound library on the player's disc (LIBSD.IRX) and are read from there.
struct Reverb {
    uint16_t set[10][32] = {};                          // the kinds: off, room, three studios, hall, space, echo, delay, pipe
    bool known = false;
    int kind = 0, size = 0, at = 0;
    std::vector<int16_t> buffer;
    int left = 0, right = 0, inLeft = 0, inRight = 0;
    bool half = false;                                  // it runs at 24 kHz

    void choose(int k)
    {
        static const int sizes[10] = {0x80, 0x26C0, 0x1F40, 0x4840, 0x6FE0, 0xADE0, 0xF6C0, 0x18040, 0x18040, 0x3C00};
        kind = std::clamp(k, 0, 9), size = sizes[kind] / 2, at = 0, left = right = 0;
        buffer.assign(size_t(size), 0);
    }
    int16_t &cell(int address) { return buffer[size_t(((at + address) % size + size) % size)]; }
    int side(const uint16_t *r, int input, bool other)
    {
        auto v = [&](int i) { return int(int16_t(r[i])); };
        auto a = [&](int i) { return int(r[i]) * 4; };  // in samples
        auto cut = [](int x) { return int16_t(std::clamp(x, -32768, 32767)); };
        const int o = other, in = input * v(30 + o) >> 15;
        const int same = a(10 + o), sameFrom = a(16 + o), across = a(18 + o), acrossFrom = a(25 - o);
        int before = cell(same - 1);
        cell(same) = cut((cut(in + (cell(sameFrom) * v(7) >> 15) - before) * v(2) >> 15) + before);
        before = cell(across - 1);
        cell(across) = cut((cut(in + (cell(acrossFrom) * v(7) >> 15) - before) * v(2) >> 15) + before);
        int out = cut((cell(a(12 + o)) * v(3) >> 15) + (cell(a(14 + o)) * v(4) >> 15) + (cell(a(20 + o)) * v(5) >> 15) + (cell(a(22 + o)) * v(6) >> 15));
        for (int k = 0; k < 2; k++) {                   // two all-pass filters
            const int place = a(26 + 2 * k + o), back = place - int(r[k]) * 4, gain = v(8 + k);
            out = cut(out - (cell(back) * gain >> 15));
            cell(place) = int16_t(out);
            out = cut((out * gain >> 15) + cell(back));
        }
        return out;
    }
    void run(int l, int r)
    {
        inLeft += l, inRight += r;
        if ((half = !half))
            return;
        if (!known || !kind || !size) {
            left = right = inLeft = inRight = 0;
            return;
        }
        left = side(set[kind], std::clamp(inLeft / 2, -32768, 32767), false), right = side(set[kind], std::clamp(inRight / 2, -32768, 32767), true);
        inLeft = inRight = 0;
        at = (at + 1) % size;
    }
} reverb;

// ---------------------------------------------------------------- what the library sets: the number names a core (bit 0), a voice (bits 1 to 5) and what is meant
void setParam(int id, int value)
{
    Core &c = core[id & 1];
    Voice &v = c.voice[std::min(id >> 1 & 31, 23)];
    switch (id & 0xFF80 ? id & 0xFF81 & ~1 : id & 0xFF00) {
    case 0x0980: c.mainLeft = value; return;
    case 0x0A80: c.mainRight = value; return;
    case 0x0B80: c.wetVolumeLeft = int16_t(value); return;
    case 0x0C80: c.wetVolumeRight = int16_t(value); return;
    case 0x0D80: c.inLeft = int16_t(value); return;
    case 0x0E80: c.inRight = int16_t(value); return;
    }
    switch (id >> 8) {
    case 0: v.left = uint16_t(value); break;
    case 1: v.right = uint16_t(value); break;
    case 2: v.pitch = uint16_t(value); break;
    case 3: v.adsr1 = uint16_t(value); break;
    case 4: v.adsr2 = uint16_t(value); break;
    case 8: c.mix = value; break;
    }
}
int getParam(int id)
{
    const Voice &v = core[id & 1].voice[std::min(id >> 1 & 31, 23)];
    return id >> 8 == 5 ? v.level : id >> 8 == 2 ? v.pitch : 0;
}
void setSwitch(int id, uint32_t value)
{
    Core &c = core[id & 1];
    switch (id >> 8) {
    case 0x15:
        for (int i = 0; i < 24; i++)
            if (value >> i & 1)
                begin(c.voice[i]), c.ended &= ~(1u << i);
        break;
    case 0x16:
        for (int i = 0; i < 24; i++)
            if (value >> i & 1 && c.voice[i].phase != Voice::OFF)
                c.voice[i].phase = Voice::RELEASE, c.voice[i].wait = 0;
        break;
    case 0x17: c.ended = 0; break;
    case 0x18: c.dryLeft = value; break;
    case 0x19: c.wetLeft = value; break;
    case 0x1A: c.dryRight = value; break;
    case 0x1B: c.wetRight = value; break;
    }
}
uint32_t getSwitch(int id) { return id >> 8 == 0x17 ? core[id & 1].ended : 0; }
void setAddress(int id, uint32_t value)
{
    Voice &v = core[id & 1].voice[std::min(id >> 1 & 31, 23)];
    if ((id & 0xFFC0) == 0x2040)
        v.start = value;
    else if ((id & 0xFFC0) == 0x2140)
        v.loop = value, v.loopSet = true;
}
uint32_t getAddress(int id)
{
    const Voice &v = core[id & 1].voice[std::min(id >> 1 & 31, 23)];
    return (id & 0xFFC0) == 0x2240 ? v.at + uint32_t(v.index / 2) : (id & 0xFFC0) == 0x2040 ? v.start : v.loop;
}
void transfer(const char *from, uint32_t to, uint32_t size)
{
    if (from && to < SIZE)
        memcpy(memory + to, from, std::min(size, SIZE - to));
}

// ---------------------------------------------------------------- the driver: three streams, each with a ring in the second processor's memory that the game fills from the disc
struct Part { int rate, stereo, left, first; };
struct Stream {
    uint32_t ring = 0;
    int size = 0, write = 0, read = 0, half = 0, played = 0, volume = 0, wanted = 0, scale = 0, flags = 0;
    Part part[33] = {};
    int parts = 0;
    bool started = false;
} streams[3];
const int VOICE[3] = {19, 21, 22}, PITCH[3] = {4096, 2046, 2046};       // music has two voices at 48 kHz; the second stream one, the third two at 24 kHz
bool runs = false, stereo = true, force = true;

uint32_t buffer(int n) { return 0x5010 + uint32_t(n) * 0x1000; }        // two halves of 2 KB in the chip's memory

void driverStarts()
{
    runs = false;
    setSwitch(0x1601, 0x1Fu << 19);
    static uint8_t silence[0x1000];
    for (int i = 0; i < 0x1000; i += 16)
        silence[i + 1] = 2;
    silence[1] = 6, silence[0xFF1] = 3;
    for (int v = 19, n; v < 24; v++) {
        n = v < 21 ? 0 : v < 22 ? 1 : 2;
        const int id = v << 1 | 1;
        setParam(id, 0x3FFF), setParam(id | 0x100, 0x3FFF), setParam(id | 0x200, PITCH[n]), setAddress(id | 0x2040, buffer(n)), setAddress(id | 0x2140, buffer(n));
        setParam(id | 0x300, 0xFF), setParam(id | 0x400, 0x1FC0);
    }
    for (int n = 0; n < 3; n++) {
        memcpy(memory + buffer(n), silence, sizeof silence);
        streams[n].wanted = 0x3FFF, streams[n].volume = 0, streams[n].scale = 0x100;
    }
    streams[0].flags |= 2, streams[2].flags |= 2;
    setSwitch(0x1501, 0x1Fu << 19);
    force = runs = true;
}

// Every six milliseconds: moves the volumes, and puts the next half of one stream in place when its voices have gone on to the other
void driverTicks()
{
    for (int n = 0; n < 3; n++) {
        Stream &s = streams[n];
        if (s.volume == s.wanted && !force)
            continue;
        if (s.wanted < s.volume)
            s.volume = std::max(s.volume - 0x20, s.wanted);
        else if (s.volume < s.wanted)
            s.volume = std::min(s.volume + (n ? 0xC0 : 0x40), s.wanted);
        const int v = s.volume * s.scale >> 8, id = VOICE[n] << 1 | 1;
        if (s.flags & 2) {
            setParam(id, v), setParam(id | 0x100, stereo ? 0 : v);
            setParam(id + 2, stereo ? 0 : v), setParam((id + 2) | 0x100, v);
        } else
            setParam(id, v), setParam(id | 0x100, v);
    }
    force = false;
    for (int n : {1, 0, 2}) {
        Stream &s = streams[n];
        if (!s.size)
            continue;
        const int id = VOICE[n] << 1 | 1;
        int there = (s.write - s.read + s.size) % s.size, piece = 0x800;
        const bool twice = s.flags & 2 && !s.part[0].stereo;            // one voice for both sides
        if (twice)
            piece = 0x400;
        if (!s.started && there >= piece)
            s.started = true;
        const int half = getAddress(id | 0x2240) - buffer(n) > 0x800;
        if (half == s.half)
            continue;
        if (there < piece)
            s.started = false;
        uint8_t data[0x800] = {};
        if (s.started) {
            const char *from = iopMemory(s.ring + uint32_t(s.read), size_t(piece));
            if (from) {
                memcpy(data, from, size_t(piece));
                if (twice)
                    memcpy(data + 0x400, from, 0x400);
            }
        }
        for (int i = 1; i < 0x800; i += 16)
            data[i] = uint8_t((data[i] & ~7) | 2);
        const uint32_t to = buffer(n) + (half ? 0 : 0x800);
        if (s.flags & 2) {
            setAddress(id | 0x2140, to), setAddress((id + 2) | 0x2140, to + 0x400);
            data[0x3F1] |= 1, data[0x7F1] |= 1;
        } else if (half)
            data[1] |= 6;
        else
            data[0x7F1] |= 1;
        memcpy(memory + to, data, sizeof data);
        if (s.started) {
            if (s.part[0].first & 1)
                s.played = 0, s.part[0].first &= ~1;
            s.read = (s.read + piece) % s.size;
            s.played += piece;
            if (s.parts > 0 && (s.part[0].left -= piece) <= 0) {
                memmove(s.part, s.part + 1, sizeof(Part) * size_t(s.parts - 1));
                s.parts--;
            }
        }
        s.half = half;
        break;                                                          // one transfer at a time
    }
}

void driver(int command, const int *in, int *out)
{
    Stream &s = streams[std::clamp(in[0], 0, 2)];
    switch (command & 0xFFF0) {
    case 0x20: driverStarts(); break;
    case 0x30: s = Stream(), s.ring = uint32_t(in[1]), s.size = in[2]; break;
    case 0x40:
        if (!s.size)
            break;
        s.write = (s.write + in[1]) % s.size;
        if (s.parts < 32) {
            const int16_t *h = (const int16_t *)(in + 3);
            s.part[s.parts++] = {in[2], h[0], in[1], h[1]};
        }
        break;
    case 0x50:
        for (int n = 0; n < 3; n++)
            out[n * 4] = streams[n].write, out[n * 4 + 1] = streams[n].read, out[n * 4 + 2] = streams[n].volume, out[n * 4 + 3] = streams[n].played;
        break;
    case 0x60:
        if (!s.size)
            break;
        s.write = (s.write + 0x7FF) & ~0x7FF, s.read = s.write % s.size, s.played = s.parts = 0;
        break;
    case 0x70: s.wanted = in[1]; break;
    case 0x80: stereo = in[0], streams[0].scale = in[1], streams[1].scale = in[2], streams[2].scale = in[3], force = true; break;
    case 0xB0: runs = false; break;
    case 0xC0: runs = true; break;
    }
}

const void *client = nullptr;
}  // namespace

void soundRender(int16_t *to, int frames)
{
    static int wait = 0;
    std::lock_guard<std::mutex> l(lock);
    for (int i = 0; i < frames; i++) {
        if (wait-- <= 0) {
            wait = 288 - 1;                             // six milliseconds
            if (runs)
                driverTicks();
        }
        int dry[2][2] = {}, wet[2] = {};
        for (int c = 0; c < 2; c++) {
            Core &k = core[c];
            for (int n = 0; n < 24; n++) {
                const Voice &v = k.voice[n];
                if (v.phase == Voice::OFF)
                    continue;
                const int left = volume(v.left), right = volume(v.right), s = play(k, n);
                if (k.dryLeft >> n & 1)
                    dry[c][0] += s * left >> 15;
                if (k.dryRight >> n & 1)
                    dry[c][1] += s * right >> 15;
                if (c && k.wetLeft >> n & 1)
                    wet[0] += s * left >> 15;
                if (c && k.wetRight >> n & 1)
                    wet[1] += s * right >> 15;
            }
        }
        // the first core's sound goes through the second one, and its reverb
        int first[2];
        for (int side = 0; side < 2; side++) {
            first[side] = std::clamp(dry[0][side], -32768, 32767) * volume(side ? core[0].mainRight : core[0].mainLeft) >> 15;
            first[side] = first[side] * (side ? core[1].inRight : core[1].inLeft) >> 15;
            if (core[1].mix & (side ? 1 : 2))
                wet[side] += first[side];
        }
        reverb.run(wet[0], wet[1]);
        for (int side = 0; side < 2; side++) {
            int both = dry[1][side] + (core[1].mix & (side ? 4 : 8) ? first[side] : 0);
            both += (side ? reverb.right : reverb.left) * (side ? core[1].wetVolumeRight : core[1].wetVolumeLeft) >> 15;
            both = std::clamp(both, -32768, 32767) * volume(side ? core[1].mainRight : core[1].mainLeft) >> 15;
            *to++ = int16_t(std::clamp(both, -32768, 32767));
        }
    }
}

// Everything at once, with the voices that sound (keep.h)
void keepSound(bool keep)
{
    struct All {
        std::vector<uint8_t> memory;
        Core core[2];
        Stream streams[3];
        bool runs, stereo, force;
        Reverb reverb;
        const void *client;
    };
    static std::unique_ptr<All> all;
    std::lock_guard<std::mutex> l(lock);
    if (keep) {
        all.reset(new All{{memory, memory + sizeof memory}, {core[0], core[1]}, {streams[0], streams[1], streams[2]}, runs, stereo, force, reverb, client});
        return;
    }
    if (!all)
        return;
    memcpy(memory, all->memory.data(), sizeof memory);
    std::copy(all->core, all->core + 2, core), std::copy(all->streams, all->streams + 3, streams);
    runs = all->runs, stereo = all->stereo, force = all->force, reverb = all->reverb, client = all->client;
    all.reset();
}

void soundLibrary(const std::vector<unsigned char> &irx)
{
    for (size_t i = 64; i + 9 * 64 <= irx.size(); i += 2) {
        uint16_t r[4];
        memcpy(r, &irx[i], sizeof r);
        if (r[0] != 0x7D || r[1] != 0x5B || r[2] != 0x6D80 || r[3] != 0x54B8)       // the beginning of "room", the second kind
            continue;
        memcpy(reverb.set, &irx[i - 64], sizeof reverb.set);
        reverb.known = true;
        return;
    }
}

// ---------------------------------------------------------------- the calls of the game
extern "C" {

int sceSdRemoteInit() { return 0; }

// Functions of the library on the other processor, by their number
int sceSdRemote(int, int function, ...)
{
    va_list a;
    va_start(a, function);
    std::lock_guard<std::mutex> l(lock);
    int r = 0;
    switch (function) {
    case 0x8010: { const int id = va_arg(a, int); setParam(id, va_arg(a, int)); break; }
    case 0x8020: r = getParam(va_arg(a, int)); break;
    case 0x8030: { const int id = va_arg(a, int); setSwitch(id, uint32_t(va_arg(a, int))); break; }
    case 0x8040: r = int(getSwitch(va_arg(a, int))); break;
    case 0x8050: { const int id = va_arg(a, int); setAddress(id, uint32_t(va_arg(a, int))); break; }
    case 0x8060: r = int(getAddress(va_arg(a, int))); break;
    case 0x80B0: {                                      // a list of the first three kinds
        struct Command { uint16_t kind, id; int value; };
        const uint32_t at = uint32_t(va_arg(a, int));
        va_arg(a, int);
        const int n = va_arg(a, int);
        if (const Command *c = (const Command *)iopMemory(at, size_t(n) * sizeof(Command)))
            for (int i = 0; i < n; i++)
                c[i].kind == 1 ? setParam(c[i].id, c[i].value) : c[i].kind == 2 ? setSwitch(c[i].id, uint32_t(c[i].value)) : setAddress(c[i].id, uint32_t(c[i].value));
        break;
    }
    case 0x80D0: {
        va_arg(a, int), va_arg(a, int);
        const uint32_t from = uint32_t(va_arg(a, int)), to = uint32_t(va_arg(a, int));
        const int size = va_arg(a, int);
        transfer(iopMemory(from, size_t(size)), to, uint32_t(size));
        r = size;
        break;
    }
    case 0x80F0: r = 1; break;                          // the transfer is over
    case 0x81A0: case 0x81B0: {                         // which reverb, and how loud
        struct Effect { int core, kind; int16_t left, right; int delay, feedback; };
        if (va_arg(a, int) != 1)
            break;
        const Effect e = *va_arg(a, const Effect *);
        if ((e.kind & 0xFF) != reverb.kind || reverb.buffer.empty())
            reverb.choose(e.kind & 0xFF);
        core[1].wetVolumeLeft = e.left, core[1].wetVolumeRight = e.right;
        break;
    }
    }
    va_end(a);
    return r;
}

int sceSdTransToIOP(const void *from, unsigned to, int size, int)
{
    std::lock_guard<std::mutex> l(lock);
    char *p = iopMemory(to, size_t(size));
    if (!p)
        return -1;
    memcpy(p, from, size_t(size));
    return size;
}

int sceSifBindRpc(void *c, int number, int)
{
    int serve = 1;                                      // the game waits until this is set
    memcpy((char *)c + 0x24, &serve, 4);
    if (number == 0x163A5)
        client = c;
    return 0;
}
int sceSifCallRpc(void *c, int number, int, const void *in, int inSize, void *out, int outSize, void *, void *)
{
    if (c != client || !client)
        return 0;
    std::lock_guard<std::mutex> l(lock);
    int words[16] = {}, answer[16] = {};
    memcpy(words, in, size_t(std::clamp(inSize, 0, 64)));
    driver(number, words, answer);
    memcpy(out, answer, size_t(std::clamp(outSize, 0, 64)));
    return 0;
}

}  // extern "C"
