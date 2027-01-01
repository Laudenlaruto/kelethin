// The worlds of the levels, set up by the game's code here and by the PS2's own instructions (port/ee), and compared word by word.
//   leveltest <image> [part of parts]
#include "leveltest.h"
#include "../data/data.h"
#include "../data/functions.h"
#include "../ee/ee.h"
#include "../platform/disc.h"
#include "../platform/platform.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

static const uint32_t HEAP = 0x900000, HEAP_SIZE = 0x6F0000, WORLD = 0x1400000;       // free memory of the PS2

static uint32_t need(EE &ee, const char *name)
{
    uint32_t a = ee.find(name);
    if (!a)
        printf("%s is not in the executable\n", name), exit(1);
    return a;
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IOLBF, 0);
    if (argc < 2 || !disc::open(argv[1]))
        return printf("%s\n", argc < 2 ? "leveltest <image>" : disc::problem.c_str()), 1;
    data::function = gameFunction;
    std::vector<unsigned char> program = disc::whole("SLUS_205.65");
    if (!data::load(program))
        return printf("%s\n", data::problems[0].c_str()), 1;
    FILE *f = fopen("build/port/program.elf", "wb");
    fwrite(program.data(), 1, program.size(), f);
    fclose(f);
    int part = argc > 3 ? atoi(argv[2]) : 0, parts = argc > 3 ? atoi(argv[3]) : 1;
    startLevels();
    const unsigned random = getenv("RANDOM_LEVEL") ? unsigned(atoi(getenv("RANDOM_LEVEL"))) : 1234;      // other numbers, other levels
    EE::cutDivision = getenv("CUT") != nullptr;

    std::vector<std::string> levels;
    for (int layer = 0; layer < 2; layer++)
        for (std::string n : disc::list("\\BG\\DATA", layer))
            if (n.size() > 4 && n.substr(n.size() - 4) == ".GOB") {
                n.resize(n.size() - 4);
                for (char &c : n)
                    c = char(tolower(c));
                levels.push_back(n);
            }
    std::sort(levels.begin(), levels.end());
    levels.erase(std::unique(levels.begin(), levels.end()), levels.end());

    // a level for every entrance the game knows of; without one: ""
    struct Visit { std::string first, second; int memory; };
    std::vector<Visit> visits;
    for (const std::string &l : levels) {
        size_t before = visits.size();
        int memory = 0;
        for (int i = 0; const char *n = levelInTable(i); i++) {
            if (std::string(n).substr(0, l.size() + 1) == l + "_")
                visits.push_back({l, n + l.size() + 1, levelMemory(i)});
            if (l == n)
                memory = levelMemory(i);
        }
        if (visits.size() == before)
            visits.push_back({l, "", memory});
    }
    const char *only = argc > 4 ? argv[4] : nullptr;

    int bad = 0, done = 0;
    long words = 0, pointers = 0;
    for (size_t i = 0; i < visits.size(); i++) {
        if (int(i % size_t(parts)) != part || (only && visits[i].first != only))
            continue;
        const std::string &level = visits[i].first, &entrance = visits[i].second;
        const std::string title = level + (entrance.empty() ? "" : "_" + entrance);
        // the PS2
        EE ee("build/port/program.elf");
        ee.limit = 3000000000;
        int again = 0;                                          // how often the generator threw a layout away
        ee.instead("scePrintf", [&](EE &e) {
            std::string s = e.text(uint32_t(e.r[4].lo));
            again += s.find("reseeding") != std::string::npos;
            if (getenv("SAY"))
                fprintf(stderr, "[%s]", s.c_str());
            if (again > 200)
                e.error = "200 layouts thrown away";
        });
        ee.instead("_engineCheckStack__FPCci", [](EE &) {});   // looks for a mark that only the start of the game leaves
        ee.instead("cdLoad__FPcPvii", [](EE &e) {
            std::vector<unsigned char> d = disc::whole(("\\BG\\DATA\\" + e.text(uint32_t(e.r[4].lo))).c_str());
            size_t size = e.r[6].lo ? size_t(uint32_t(e.r[6].lo)) : d.size(), from = uint32_t(e.r[7].lo);
            size = std::min(size, d.size() > from ? d.size() - from : 0);
            memcpy(&e.at<char>(uint32_t(e.r[5].lo)), d.data() + from, size);
        });
        auto call = [&](const char *name, std::vector<uint64_t> a) { ee.call(need(ee, name), a.data(), int(a.size()), nullptr, 0); };
        call("memInit__FPvi", {HEAP, HEAP_SIZE});
        call("blockAllocInit__Fv", {});
        call("listInit__Fv", {});
        call("textureAllocateCacheBuffer__Fv", {});             // the generator of random levels works in it
        std::vector<unsigned char> gob = disc::whole(("\\BG\\DATA\\" + level + ".GOB").c_str());
        uint32_t size = 0;
        for (size_t m = 0; gob[m] && !size; m += 40) {
            uint32_t at, count, w[3];
            memcpy(&at, &gob[m + 32], 4);
            count = gob[at] | gob[at + 1] << 8;
            for (uint32_t k = 0; k < count && !size; k++) {
                memcpy(w, &gob[at + 4 + 12 * k], 12);
                std::string n = (char *)&gob[at + w[0]];
                if (n.size() > 6 && n.substr(n.size() - 6) == ".world") {
                    size = w[2];
                    memcpy(&ee.at<char>(WORLD), &gob[at + w[1]], size);
                }
            }
        }
        strcpy(&ee.at<char>(need(ee, "engineCurrentLevelName")), level.c_str());
        uint32_t name = need(ee, "levelName");
        strcpy(&ee.at<char>(name + 0x51), level.c_str());
        strcpy(&ee.at<char>(name + 0xA1), entrance.c_str());
        ee.at<signed char>(name + 0xF1) = -1;
        ee.at<int>(need(ee, "megatile_ramkmax")) = visits[i].memory;
        ee.at<uint32_t>(need(ee, "syncRandState")) = random;
        ee.at<uint32_t>(need(ee, "world")) = WORLD;
        call("worldInitWorld__FP12_worldHeader", {WORLD});
        if (ee.error) {
            printf("%-13s the reference stopped: %s at %08x\n", title.c_str(), ee.error, ee.last);
            bad++;
            continue;
        }
        int theirs = int(ee.r[2].lo);
        // here
        int length = 0, result = 0;
        unsigned char *w;
        {
            PS2Numbers numbers;
            w = setUpWorld(level.c_str(), entrance.c_str(), visits[i].memory, &length, &result, random);
        }
        if (!w || length != int(size)) {
            printf("%-13s was not found by the game (%d bytes, %u on the disc)\n", title.c_str(), length, size);
            bad++;
            continue;
        }
        // two blocks: the world, and what the generator of random levels made. A pointer is the same when it points to the same place of one of them.
        struct Block { unsigned char *here; uint32_t ps2, size; } block[2] = {{w, WORLD, size}, {nullptr, 0, 0}};
        int made = 0;
        block[1].here = generated(&made);                       // the heap may round it up by 0x140 bytes; nobody writes there, so it reads a5 on both sides
        block[1].ps2 = ee.at<uint32_t>(need(ee, "mt_dyndat"));
        if (block[1].ps2)
            block[1].size = ee.at<uint32_t>(block[1].ps2 - 0x1C + 4);          // the heap's note in front of it
        if (!block[1].here != !block[1].ps2 || (block[1].here && std::abs(made - int(block[1].size)) > 0x140)) {
            printf("%-13s made %d bytes here, %u on the PS2\n", title.c_str(), made, block[1].size);
            bad++;
            dropWorld();
            continue;
        }
        const char *mistake = getenv("MISTAKE");                // for a test of this test: change a word, or a pointer
        if (mistake && *mistake == 'w')
            w[size / 2] ^= 1;
        if (mistake && *mistake == 'p')
            for (uint32_t k = 0; k + 4 <= size; k += 4)
                if (uint32_t p = ee.at<uint32_t>(WORLD + k); p > WORLD + 64 && p < WORLD + size) {
                    w[k] += 4;
                    break;
                }
        int different = 0, inside = 0;
        std::string first;
        for (int which = 0; which < 2 && block[which].here; which++)
            for (uint32_t k = 0; k + 4 <= std::min(block[which].size, which ? uint32_t(made) : size); k += 4) {
                uint32_t a, b = ee.at<uint32_t>(block[which].ps2 + k);
                memcpy(&a, block[which].here + k, 4);
                if (a == b)
                    continue;
                bool same = false;
                for (const Block &t : block) {
                    uint32_t base = t.here ? uint32_t((char *)t.here - gameMemory) : 0;
                    same |= t.here && a - base == b - t.ps2 && a - base <= t.size;
                }
                if (same) {
                    inside++;
                    continue;
                }
                if (getenv("ALL")) {                            // where the two point, as places in the two blocks
                    auto place = [&](uint32_t v, uint32_t x, uint32_t y) { char t[60]; snprintf(t, sizeof t, v - x < size ? "world+%#x" : v - y <= block[1].size ? "made+%#x" : "%#x", v - x < size ? v - x : v - y <= block[1].size ? v - y : v); return std::string(t); };
                    printf("  %s+%#x: %s, the PS2 %s\n", which ? "made" : "world", k, place(a, uint32_t((char *)w - gameMemory), uint32_t((char *)block[1].here - gameMemory)).c_str(), place(b, WORLD, block[1].ps2).c_str());
                }
                if (different++ < 3) {
                    char t[80];
                    snprintf(t, sizeof t, " %s+%#x: %08x, the PS2 %08x;", which ? "made" : "", k, a, b);
                    first += t;
                }
            }
        size += block[1].size;
        words += size / 4;
        pointers += inside;
        done++;
        bool same = !different && result == theirs && worldRandom() == ee.at<uint32_t>(need(ee, "syncRandState"));
        bad += !same;
        printf("%-13s %8u bytes, %6d pointers, %d tries: %s%s\n", title.c_str(), size, inside, again + 1, same ? "the same" : (std::to_string(different) + " words differ").c_str(), first.c_str());
        dropWorld();
    }
    printf("levels %d, words %ld, pointers %ld, different levels %d\n", done, words, pointers, bad);
    return bad != 0;
}
