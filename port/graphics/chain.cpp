// The way of a drawing list to the chips: the DMA controller's source chains and VIF1, which unpacks data and programs into the VU and starts it (ps2draw.h).
// Everything happens at once here: a program that is started has run to its end before the next code is looked at, so the codes that wait for something (FLUSH and so on) have nothing to do.
#include "ps2draw.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <set>

namespace ps2 {
namespace {
// Where the words that VIF1 is given now lie, for the messages (0 = not known); `words` itself is not told.
thread_local uint32_t source = 0;

// Notes something that is not there, once each: `what` tells one kind from another, the place is that of the first.
void note(std::vector<std::string> &list, const std::string &what, uint32_t at)
{
    for (const std::string &s : list)
        if (s.compare(0, what.size(), what) == 0 && (s.size() == what.size() || s.compare(what.size(), 4, " at ") == 0)) return;
    char where[24] = "";
    if (at) snprintf(where, sizeof where, " at 0x%X", at);
    list.push_back(what + where);
}
std::string text(const char *format, unsigned a)
{
    char s[160];
    snprintf(s, sizeof s, format, a);
    return s;
}

enum { NOP = 0x00, STCYCL, OFFSET, BASE, ITOP, STMOD, MSKPATH3, MARK, FLUSHE = 0x10, FLUSH, FLUSHA = 0x13, MSCAL, MSCALF, MSCNT = 0x17,
       STMASK = 0x20, STROW = 0x30, STCOL, MPG = 0x4A, DIRECT = 0x50, DIRECTHL, UNPACK = 0x60 };

// What an UNPACK code says, together with the cycle in force
struct Unpacking {
    int fields, bits;               // of one element: 1 to 4 fields of 32, 16 or 8 bits; V4-5 is one of 16
    bool colour;                    // V4-5
    int num, cl, wl;                // writes, and the cycle: CL quadwords on for every WL written (CL >= WL), or CL of every WL writes have data (CL < WL)
    int elements;                   // read from the stream
    size_t words;                   // their size, filled up to a word
    Unpacking(uint32_t code, uint32_t cycle)
    {
        int vn = code >> 26 & 3, vl = code >> 24 & 3;
        colour = vl == 3;
        fields = colour ? 1 : vn + 1;
        bits = colour ? 16 : 32 >> vl;
        num = code >> 16 & 0xFF ? code >> 16 & 0xFF : 256;
        cl = cycle & 0xFF;
        wl = cycle >> 8 & 0xFF ? cycle >> 8 & 0xFF : 256;
        elements = cl >= wl ? num : num / wl * cl + std::min(num % wl, cl);
        words = ((size_t)elements * fields * bits + 31) / 32;
    }
};
// All formats but V2-5, V3-5 and S-5
bool isUnpack(int cmd) { return (cmd & 0x60) == UNPACK && ((cmd & 3) != 3 || (cmd & 15) == 15); }

// How many words of data follow a code
size_t dataWords(uint32_t code, uint32_t cycle)
{
    int cmd = code >> 24 & 0x7F;
    switch (cmd) {
    case STMASK: return 1;
    case STROW: case STCOL: return 4;
    case MPG: return (code >> 16 & 0xFF ? code >> 16 & 0xFF : 256) * 2;
    case DIRECT: case DIRECTHL: return (code & 0xFFFF ? code & 0xFFFF : 0x10000) * 4;
    }
    return isUnpack(cmd) ? Unpacking(code, cycle).words : 0;
}

void unpack(Chain &c, uint32_t code, const uint8_t *data)
{
    Unpacking u(code, c.cycle);
    bool useMask = code >> 28 & 1, isUnsigned = code >> 14 & 1;
    uint32_t address = (code & 0x3FF) + (code >> 15 & 1 ? c.tops : 0);
    int size = u.bits / 8;
    size_t bytes = u.words * 4;
    // The usual cases: every write has data and nothing is masked or added. The w of V3 is the next element's first field, as below.
    if (!useMask && !c.mode && u.cl >= u.wl && !u.colour && !(u.fields == 3 && u.bits != 32)) {
        uint8_t *const memory = c.vu.data;
        auto each = [&](auto one) {
            uint32_t to = address;
            for (int i = 0, turn = 0; i < u.num; i++) {
                one(memory + (to++ & 0x3FF) * 16, i);
                if (++turn == u.wl) turn = 0, to += uint32_t(u.cl - u.wl);
            }
        };
        if (u.bits == 32 && u.fields == 4) each([&](uint8_t *to, int i) { memcpy(to, data + i * 16, 16); });
        else if (u.bits == 32 && u.fields == 3) each([&](uint8_t *to, int i) {
            if (i + 1 < u.num) memcpy(to, data + i * 12, 16);
            else memcpy(to, data + i * 12, 12), memset(to + 12, 0, 4);
        });
        else {
            auto copies = [&](auto kind, auto count) {      // the count as a type: copies of a fixed size
                using T = decltype(kind);
                constexpr int fields = decltype(count)::value;
                each([&](uint8_t *to, int i) {
                    T v[4];
                    memcpy(v, data + size_t(i * fields) * sizeof(T), size_t(fields) * sizeof(T));
                    if (fields == 1) v[1] = v[2] = v[3] = v[0];
                    else if (fields == 2) v[2] = v[0], v[3] = v[1];
                    const uint32_t out[4] = {uint32_t(v[0]), uint32_t(v[1]), uint32_t(v[2]), uint32_t(v[3])};
                    memcpy(to, out, 16);
                });
            };
            auto wide = [&](auto kind) {
                if (u.fields == 1) copies(kind, std::integral_constant<int, 1>());
                else if (u.fields == 2) copies(kind, std::integral_constant<int, 2>());
                else copies(kind, std::integral_constant<int, 4>());
            };
            if (u.bits == 32) wide(uint32_t());
            else if (u.bits == 16 && isUnsigned) wide(uint16_t());
            else if (u.bits == 16) wide(int16_t());
            else if (isUnsigned) wide(uint8_t());
            else wide(int8_t());
        }
        c.unpacks++;
        return;
    }
    // Field number n of the stream. Only the w of the last V3 element asks for more than there is: it gets what fills up the word, else 0 (the hardware: whatever comes next).
    auto field = [&](int n) -> uint32_t {
        if ((size_t)(n + 1) * size > bytes) return 0;
        const uint8_t *p = data + n * size;
        if (size == 4) { uint32_t v; memcpy(&v, p, 4); return v; }
        if (size == 2) { uint16_t v; memcpy(&v, p, 2); return isUnsigned ? v : (uint32_t)(int16_t)v; }
        return isUnsigned ? *p : (uint32_t)(int8_t)*p;
    };
    if (!(c.cycle >> 8 & 0xFF)) note(c.unknown, "VIF1: UNPACK with WL = 0 (taken as 256)", source);
    if (c.mode == 3 && !u.colour) note(c.unknown, "VIF1: UNPACK with mode 3 (the data goes in as it is)", source);
    uint32_t value[4] = {};         // the last element, as it was written where the mask let it through
    int element = 0;
    for (int i = 0; i < u.num; i++) {
        int turn = i % u.wl;        // which write of the cycle
        bool filling = turn >= u.cl;
        if (!filling) {
            if (u.colour) {
                uint16_t v;
                memcpy(&v, data + element * 2, 2);
                value[0] = (v & 31) << 3; value[1] = (v >> 5 & 31) << 3; value[2] = (v >> 10 & 31) << 3; value[3] = v >> 15 << 7;
            } else {
                int first = element * u.fields;
                for (int f = 0; f < 4; f++) value[f] = field(u.fields == 1 ? first : u.fields == 2 ? first + (f & 1) : first + f);
            }
            element++;
        }
        uint32_t to = (address + (u.cl >= u.wl ? i / u.wl * u.cl + turn : i)) & 0x3FF;
        int row = std::min(turn, 3);            // of the mask, and the column register: the fourth write and all behind it share one
        for (int f = 0; f < 4; f++) {
            uint32_t out;
            switch (useMask ? c.mask >> (row * 8 + f * 2) & 3 : 0) {
            case 0:
                if (filling) note(c.unknown, "VIF1: UNPACK fills with fields that no mask gives a value (the last ones written are repeated)", source);
                else if (!u.colour && c.mode == 1) value[f] += c.row[f];                // whole numbers, also when the fields are floats
                else if (!u.colour && c.mode == 2) value[f] = c.row[f] += value[f];
                out = value[f];
                break;
            case 1: out = c.row[f]; break;
            case 2: out = c.col[row]; break;
            default: continue;                  // write protected
            }
            memcpy(c.vu.data + to * 16 + f * 4, &out, 4);
        }
    }
    c.unpacks++;
}

// Hands whole GIF packets to the GS, one after the other
void packets(Chain &c, const uint8_t *data, size_t quadwords)
{
    // Do the packets end where the data does? If not, the rest of the last one is lost: Gs::gif starts with a tag every time.
    size_t at = 0;
    bool end = true;
    while (at < quadwords) {
        uint64_t tag;
        memcpy(&tag, data + at * 16, 8);
        size_t loops = tag & 0x7FFF, regs = tag >> 60 ? tag >> 60 : 16;
        int format = tag >> 58 & 3;
        at += 1 + (format == 0 ? loops * regs : format == 1 ? (loops * regs + 1) / 2 : loops);
        end = tag >> 15 & 1;
    }
    if (at > quadwords) note(c.unknown, "GIF: the data ends within a packet", source);
    else if (!end) note(c.unknown, "GIF: the data ends without EOP", source);
    while (quadwords) {
        size_t used = c.gs.gif(data, quadwords);
        if (!used || used > quadwords) { note(c.unknown, "GIF: a packet was not taken", source); return; }
        data += used * 16;
        quadwords -= used;
    }
}

// Starts a program, or goes on with the last one (-1): it gets the buffer that has just been filled, and the next data goes to the other one.
void start(Chain &c, int program)
{
    c.finish();
    c.top = c.tops;
    c.itop = c.itops;
    c.dbf = !c.dbf;
    c.tops = (c.dbf ? c.base + c.offset : c.base) & 0x3FF;
    c.started = program;
}

// One code with all its data
void execute(Chain &c, uint32_t code, const uint32_t *data)
{
    int cmd = code >> 24 & 0x7F;                // bit 31 asks for an interrupt
    uint32_t imm = code & 0xFFFF;
    switch (cmd) {
    case NOP: case MSKPATH3: break;
    case FLUSHE: case FLUSH: case FLUSHA: c.finish(); break;
    case STCYCL: c.cycle = imm; break;
    case OFFSET: c.offset = imm & 0x3FF; c.dbf = false; c.tops = c.base; break;
    case BASE: c.base = imm & 0x3FF; break;     // TOPS follows with the next OFFSET or program
    case ITOP: c.itops = imm & 0x3FF; break;
    case STMOD: c.mode = imm & 3; break;
    case MARK: c.mark = imm; break;
    case MSCAL: case MSCALF: start(c, imm & 0x7FF); break;
    case MSCNT: start(c, -1); break;
    case STMASK: c.mask = data[0]; break;
    case STROW: memcpy(c.row, data, 16); break;
    case STCOL: memcpy(c.col, data, 16); break;
    case MPG:
        c.finish();
        for (size_t i = 0, n = dataWords(code, 0) / 2; i < n; i++) memcpy(c.vu.code + ((imm + i) & 0x7FF) * 8, data + i * 2, 8);
        break;
    case DIRECT: case DIRECTHL:
        c.finish();
        c.directs++;
        packets(c, (const uint8_t *)data, dataWords(code, 0) / 4);
        break;
    default:
        if (isUnpack(cmd)) unpack(c, code, (const uint8_t *)data);
        else note(c.unknown, text("VIF1: unknown code 0x%02X", cmd), source);       // the chip would stop here; this goes on with the next word
    }
}

// Follows a source chain. `upper` gets the address of every tag's upper half, `data` every block; both may lie anywhere.
template <class Upper, class Data> void follow(Chain &c, uint32_t tag, Upper upper, Data data)
{
    uint32_t back[2] = {};                      // ASR0 and ASR1
    uint32_t depth = 0;
    uint32_t turns = 0;                         // no list of the game has as many tags as this by far: then it has no end
    while (true) {
        if (++turns > 1000000) { note(c.unknown, "DMA: a chain without an end", tag); return; }
        const uint8_t *p = c.memory ? c.memory(tag) : nullptr;
        if (!p) { note(c.unknown, "DMA: no memory for a tag", tag); return; }
        uint32_t w[2];
        memcpy(w, p, 8);
        uint32_t size = w[0] & 0xFFFF, id = w[0] >> 28 & 7;
        uint32_t behind = tag + 16, from = behind, next = 0;
        bool last = false;
        switch (id) {
        case 0: from = w[1]; last = true; break;                    // REFE
        case 1: next = behind + size * 16; break;                   // CNT
        case 2: next = w[1]; break;                                 // NEXT
        case 3: case 4: from = w[1]; next = behind; break;          // REF, REFS
        case 5:                                                     // CALL
            if (depth == 2) { note(c.unknown, "DMA: a third CALL within two", tag); return; }
            back[depth++] = behind + size * 16;
            next = w[1];
            break;
        case 6:                                                     // RET; the game's own lists end with one, the caller's stack being empty then
            if (depth) next = back[--depth];
            else last = true;
            break;
        case 7: last = true; break;                                 // END
        }
        c.tags++;
        upper(tag + 8, p + 8);
        if (size) {
            const uint8_t *d = c.memory(from);
            if (!d) { note(c.unknown, "DMA: no memory for the data", from); return; }
            data(from, d, size);
        }
        if (last) return;
        tag = next;
    }
}
}  // namespace

void Chain::words(const uint32_t *w, size_t count)
{
    // Codes are taken from the words given; only one whose data is not complete is kept.
    const uint32_t given = source;
    size_t at = 0;
    if (!waiting.empty()) {
        size_t need = 1 + dataWords(waiting[0], cycle), more = std::min(need - waiting.size(), count);
        waiting.insert(waiting.end(), w, w + more);
        if (waiting.size() < need) return;
        std::vector<uint32_t> whole;
        whole.swap(waiting);
        execute(*this, whole[0], whole.data() + 1);
        at = more;
    }
    while (at < count) {
        source = given ? given + (uint32_t)at * 4 : 0;
        size_t need = 1 + dataWords(w[at], cycle);
        if (need > count - at) { waiting.assign(w + at, w + count); break; }
        execute(*this, w[at], w + at + 1);
        at += need;
    }
    source = given;
}

void Chain::vif1(uint32_t tag, bool tte)
{
    auto give = [&](uint32_t address, const uint8_t *p, size_t count) {
        source = address;
        if (!(uintptr_t(p) & 3))
            words((const uint32_t *)p, count);
        else {                                  // the block need not lie on a word here
            std::vector<uint32_t> copy(count);
            memcpy(copy.data(), p, count * 4);
            words(copy.data(), count);
        }
        source = 0;
    };
    follow(*this, tag, [&](uint32_t address, const uint8_t *p) { if (tte) give(address, p, 2); },
           [&](uint32_t address, const uint8_t *p, uint32_t size) { give(address, p, (size_t)size * 4); });
    finish();
    // The next chain could bring the rest, as on the chip, so it stays; but the game ends every list with its last code.
    if (!waiting.empty()) note(unknown, text("VIF1: a chain ends within the data of code 0x%02X", waiting[0] >> 24 & 0x7F), tag);
}

std::vector<uint32_t> Chain::flat(uint32_t tag, bool tte)
{
    std::vector<uint32_t> all;
    auto add = [&](const uint8_t *p, size_t count) { all.resize(all.size() + count), memcpy(&all[all.size() - count], p, count * 4); };
    follow(*this, tag, [&](uint32_t, const uint8_t *p) { if (tte) add(p, 2); }, [&](uint32_t, const uint8_t *p, uint32_t size) { add(p, size_t(size) * 4); });
    return all;
}

void Chain::finish()
{
    if (started == -2) return;
    const int program = started;
    started = -2;
    vu.top = uint16_t(top);
    vu.itop = uint16_t(itop);
    runs++;
    if (native && program >= 0 && native(vu, program)) return;
    vu.run(program);
    if (!vu.error.empty()) note(unknown, "VU1: " + vu.error, source);
}

void Chain::gifData(const uint8_t *data, size_t quadwords) { packets(*this, data, quadwords); }

void Chain::gifChain(uint32_t tag)
{
    // A packet's tag and its picture lie in different blocks, so the whole chain is put together first.
    std::vector<uint8_t> all;
    follow(*this, tag, [](uint32_t, const uint8_t *) {}, [&](uint32_t, const uint8_t *p, uint32_t size) { all.insert(all.end(), p, p + (size_t)size * 16); });
    source = tag;
    packets(*this, all.data(), all.size() / 16);
    source = 0;
}

}  // namespace ps2
