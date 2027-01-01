// Reads the game's data from the PS2 executable: numbers as they are, 4-byte pointers and bools as this machine has them.
#include "data.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>

// The variables themselves. Their types are the game's business; here they are room, under the name the compiler looks for.
#ifdef __APPLE__
#define PREFIX "_"
// Where the game gives a variable's name itself (asm("...")), this compiler puts nothing in front of it: both names mean the same place.
#define GIVEN(name) __asm__(".globl \"" name "\"\n.set \"" name "\", \"_" name "\"");
#include "tables.inc"
#undef GIVEN
#else
#define PREFIX ""
#endif
#define TABLE(address, type, count, here, full, name) \
    extern char table_##address[here] __asm__(PREFIX name); \
    alignas(16) char table_##address[here];
#define PLACE(address, type, count, here, full) alignas(16) static char table_##address[here];
#include "tables.inc"
#undef TABLE
#undef PLACE
#define OWN(address, name) extern char own_##address[] __asm__(PREFIX name);
#include "tables.inc"
#undef OWN
#define ALIAS(second, first) __asm__(".globl " PREFIX second "\n.set " PREFIX second ", " PREFIX first);
#include "tables.inc"
#undef ALIAS

// How long the particles of the four classes live, in frames: what builds the definitions of particles needs it, before anything is loaded.
int lifeTimes[4] = {11, 30, 60, 90};

// The programs of the vector units, as they lie in the executable: everything between the two addresses of a part, and the names that the game has for places in it.
extern "C" {
alignas(16) char programsA[0x31F430 - 0x31B510], programsB[0x334760 - 0x333DF0 + 16];
// The two pictures of the legal notice: a part of the executable of their own.
alignas(128) char notices[0x118200];
}
#define PLACE_IN(name, part, offset) __asm__(".globl " PREFIX name "\n.set " PREFIX name ", " PREFIX part "+" offset);
PLACE_IN("loadVU0Program", "programsA", "0")
PLACE_IN("loadVU1Program", "programsA", "0x280")
PLACE_IN("vu1floorstart", "programsB", "0")
PLACE_IN("vu1floorend", "programsB", "0x330")
PLACE_IN("vu1mapend", "programsB", "0x660")
PLACE_IN("vu1swooshend", "programsB", "0x970")
PLACE_IN("ntsc_legallineTex", "notices", "0")
PLACE_IN("ntsc_legallinebottomTex", "notices", "0x8C100")
// Two names for places inside the saved game: the table of its levels, and their data.
PLACE_IN("D_00839850", "ramSlot", "0x1B610")
PLACE_IN("D_00839AD8", "ramSlot", "0x1B898")
#undef PLACE_IN

namespace data {

void *(*function)(uint32_t, const char *, const char *);
std::vector<std::string> problems;
int functionsWithoutCode;

namespace {

enum Kind : char { N, P, B, I, V };
struct Run {
    Kind kind;
    uint32_t ps2, here, bytes;
};
struct Type {
    uint32_t ps2, here;
    std::vector<Run> runs;
};
struct Table {
    uint32_t address, type, count, here;
    bool full;
    char *at;
    const char *name;
};
struct Function {
    uint32_t address;
    const char *old, *name;
};

#define RUN(kind, ps2, here, bytes) Run{kind, ps2, here, bytes},
#define TYPE(number, ps2, here, runs) {ps2, here, {runs}},
const std::vector<Type> types = {
#include "tables.inc"
};
#undef TYPE
#undef RUN
#define TABLE(address, type, count, here, full, name) {address, type, count, here, full, table_##address, name},
#define PLACE(address, type, count, here, full) {address, type, count, here, full, table_##address, ""},
const std::vector<Table> tables = {             // by address
#include "tables.inc"
};
#undef TABLE
#undef PLACE
const std::map<uint32_t, char *> own = {        // the C code defines these, so they have no table
#define OWN(address, name) {address, own_##address},
#include "tables.inc"
#undef OWN
};
#define FUNCTION(address, old, name) {address, old, name},
const std::vector<Function> functions = {
#include "tables.inc"
};
#undef FUNCTION

struct Part {
    uint32_t address, size;
    std::vector<unsigned char> bytes;           // with the zeros behind the file's part
};
std::vector<Part> parts;
// Part of the program like everything else here, so that the game's 4-byte pointers reach it (see gameMemory in ../platform)
char stringMemory[0x80000];
uint32_t stringsUsed;
std::map<uint32_t, char *> strings;
std::map<const void *, uint32_t> origin;        // of strings and functions, for check()

const unsigned char *original(uint32_t address, uint32_t size)
{
    for (const Part &p : parts)
        if (address >= p.address && address - p.address + (uint64_t)size <= p.size)
            return p.bytes.data() + (address - p.address);
    return nullptr;
}

uint32_t word(const unsigned char *p) { uint32_t w; memcpy(&w, p, 4); return w; }

const Table *tableAt(uint32_t address)
{
    auto i = std::upper_bound(tables.begin(), tables.end(), address, [](uint32_t a, const Table &t) { return a < t.address; });
    if (i == tables.begin())
        return nullptr;
    --i;
    return address - i->address < i->count * types[i->type].ps2 ? &*i : nullptr;
}

void problem(const char *format, const Table &t, uint32_t element, uint32_t place, uint32_t value)
{
    char line[300];
    snprintf(line, sizeof line, format, t.name[0] ? t.name : "(no name)", t.address, element, place, value);
    problems.push_back(line);
}

char *string(uint32_t address)
{
    auto &s = strings[address];
    if (!s) {
        uint32_t n = 0;
        while (const unsigned char *c = original(address + n, 1)) {
            n++;
            if (!*c)
                break;
        }
        if (!n)
            return nullptr;
        if (n > sizeof stringMemory - stringsUsed) {
            problems.push_back("stringMemory is too small");
            return nullptr;
        }
        s = stringMemory + stringsUsed;
        stringsUsed += (n + 7) & ~7u;
        memcpy(s, original(address, n), n);
        origin[s] = address;
    }
    return s;
}

void *pointer(uint32_t w, const Table &t, uint32_t element, uint32_t place)
{
    for (const Function &f : functions)
        if (f.address == w) {
            void *code = function ? function(w, f.old, f.name) : nullptr;
            if (code)
                origin[code] = w;
            else
                functionsWithoutCode++;
            return code;
        }
    if (void *p = find(w))
        return p;
    if (auto o = own.find(w); o != own.end()) {
        origin[o->second] = w;
        return o->second;
    }
    if (char *s = string(w))
        return s;
    problem("%s (%#x)[%u]+%#x: %#x is nowhere in the executable", t, element, place, w);
    return nullptr;
}

bool readFile(const char *path, std::vector<unsigned char> &file)
{
    FILE *f = fopen(path, "rb");
    if (!f) {
        problems.push_back(std::string("cannot open ") + path);
        return false;
    }
    unsigned char block[65536];
    for (size_t n; (n = fread(block, 1, sizeof block, f)) > 0;)
        file.insert(file.end(), block, block + n);
    fclose(f);
    return true;
}

bool read(const std::vector<unsigned char> &file)
{
    if (file.size() < 0x34 || memcmp(file.data(), "\177ELF\1\1", 6)) {
        problems.push_back("this is not a PS2 executable");
        return false;
    }
    uint32_t at = word(&file[0x1C]), count = file[0x2C] | file[0x2D] << 8;
    parts.clear();
    for (uint32_t i = 0; i < count && at + (i + 1) * 32 <= file.size(); i++) {
        const unsigned char *h = &file[at + i * 32];
        uint32_t offset = word(h + 4), size = word(h + 16);
        if (word(h) != 1)
            continue;
        if (offset > file.size() || size > file.size() - offset || word(h + 20) < size || word(h + 20) > 0x2000000) {
            problems.push_back("the executable is damaged");
            return false;
        }
        Part p{word(h + 8), word(h + 20), {file.begin() + offset, file.begin() + offset + size}};
        p.bytes.resize(p.size);
        parts.push_back(std::move(p));
    }
    return !parts.empty();
}

}  // namespace

void *find(uint32_t address)
{
    const Table *t = tableAt(address);
    if (!t)
        return nullptr;
    const Type &type = types[t->type];
    uint32_t element = (address - t->address) / type.ps2, place = (address - t->address) % type.ps2;
    if (!place)
        return t->at + element * type.here;
    for (const Run &r : type.runs)
        if (place >= r.ps2 && place - r.ps2 < (r.kind == N ? r.bytes : 4))
            return t->at + element * type.here + r.here + (place - r.ps2);
    return nullptr;
}

bool load(const char *executable)
{
    problems.clear();
    std::vector<unsigned char> file;
    return readFile(executable, file) && load(file);
}

bool load(const std::vector<unsigned char> &executable)
{
    problems.clear();
    strings.clear();
    stringsUsed = 0;
    origin.clear();
    functionsWithoutCode = 0;
    if (!read(executable))
        return false;
    for (auto [to, from, size] : {std::tuple<char *, uint32_t, uint32_t>{programsA, 0x31B510, sizeof programsA}, {programsB, 0x333DF0, 0x970}, {notices, 0x1E00000, sizeof notices}}) {
        const unsigned char *p = original(from, size);
        if (!p) {
            problems.push_back("the programs of the vector units are not in this executable");
            return false;
        }
        memcpy(to, p, size);
    }
    if (const unsigned char *p = original(0x37F720, sizeof lifeTimes); !p || memcmp(p, lifeTimes, sizeof lifeTimes)) {
        problems.push_back("lifeTimes has other values in this executable");
        return false;
    }
    for (const Table &t : tables) {
        const Type &type = types[t.type];
        memset(t.at, 0, t.here);
        if (!t.full)
            continue;
        const unsigned char *from = original(t.address, t.count * type.ps2);
        if (!from) {
            problem("%s (%#x)[%u]+%#x: not in this executable (%#x)", t, 0, 0, t.address);
            continue;
        }
        for (uint32_t i = 0; i < t.count; i++)
            for (const Run &r : type.runs) {
                const unsigned char *a = from + i * type.ps2 + r.ps2;
                char *b = t.at + i * type.here + r.here;
                if (r.kind == N)
                    memcpy(b, a, r.bytes);
                else if (r.kind == B)
                    *b = word(a) != 0;
                else if (r.kind == I) {
                    int64_t w = int32_t(word(a));
                    memcpy(b, &w, sizeof w);
                }
                else if (r.kind == P && word(a)) {
                    void *p = pointer(word(a), t, i, r.ps2);
                    memcpy(b, &p, sizeof p);
                }
            }
    }
    return problems.empty();
}

Result check()
{
    Result result{};
    std::map<const char *, const Table *> here;
    for (const Table &t : tables)
        here[t.at] = &t;
    auto back = [&](const char *p) -> uint32_t {
        if (!p)
            return 0;
        if (auto s = origin.find(p); s != origin.end())
            return s->second;
        auto i = here.upper_bound(p);
        if (i == here.begin())
            return 1;
        const Table &t = *(--i)->second;
        const Type &type = types[t.type];
        uint32_t element = uint32_t((p - t.at) / type.here), place = uint32_t((p - t.at) % type.here);
        if (element >= t.count)
            return 1;
        for (const Run &r : type.runs)
            if (place >= r.here && place - r.here < (r.kind == N ? r.bytes : r.kind == B ? 1 : 8))
                return t.address + element * type.ps2 + r.ps2 + (place - r.here);
        return place ? 1 : t.address + element * type.ps2;
    };
    for (const Table &t : tables) {
        if (!t.full)
            continue;
        const Type &type = types[t.type];
        std::vector<unsigned char> again(t.count * type.ps2);
        for (uint32_t i = 0; i < t.count; i++)
            for (const Run &r : type.runs) {
                const char *b = t.at + i * type.here + r.here;
                unsigned char *a = &again[i * type.ps2 + r.ps2];
                uint32_t w = 0;
                if (r.kind == N) {
                    memcpy(a, b, r.bytes);
                    continue;
                }
                if (r.kind == B)
                    w = *b;
                else if (r.kind == I)
                    memcpy(&w, b, 4);
                else if (r.kind == P) {
                    const char *p;
                    memcpy(&p, b, sizeof p);
                    w = back(p);
                    result.pointers++;
                    uint32_t want = word(original(t.address, t.count * type.ps2) + i * type.ps2 + r.ps2);
                    if (!p && want)
                        for (const Function &f : functions)
                            if (f.address == want)
                                w = want;           // counted in functionsWithoutCode
                }
                memcpy(a, &w, 4);
            }
        const unsigned char *want = original(t.address, uint32_t(again.size()));
        result.tables++;
        result.elements += t.count;
        result.bytes += long(again.size());
        if (memcmp(want, again.data(), again.size())) {
            uint32_t i = 0;
            while (want[i] == again[i])
                i++;
            result.different++;
            problem("%s (%#x)[%u]+%#x: the way back gives another value, %#x", t, i / type.ps2, i % type.ps2, again[i]);
        }
    }
    result.strings = int(strings.size());
    return result;
}

}  // namespace data
