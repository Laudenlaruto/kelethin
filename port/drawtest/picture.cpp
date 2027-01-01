// Pictures of a level: the game plays, and everything it sends to its drawing hardware is carried out by the reference renderer (port/graphics). Either the original does that in the
// interpreter (port/ee), or the game's code here, or both, and then their lists are compared.
//   picture <image> <level> <frames> <file.png> [ps2|mac|both]       with both, the original's picture goes to <file>-ps2.png
//   EVERY=1 compares every frame and stops at the first one that differs, WORDS=1 shows the words that do
//   FIGHT=1 puts the player in front of an enemy every 60 frames and lets it hit; it presses the other buttons, too (inventory, map)
//   LIST=1 prints the records of the last frame, ONLY=a-b draws only some of them, WALK=1 lets the player walk
#include "../data/data.h"
#include "../data/functions.h"
#include "../graphics/frame.h"
#include "../platform/disc.h"
#include "../platform/drawing.h"
#include "../platform/platform.h"
#include "../playtest/compare.h"
#include "../playtest/playtest.h"
#include "../reference/original.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#ifdef __APPLE__
#include <mach-o/getsect.h>
#include <mach-o/ldsyms.h>
#else
extern "C" char _end[];                      // where the program's own memory ends; the linker gives it
#endif

extern char *gameMemory;
extern int (*seedOfAddress)(const void *);         // platform/device.cpp
static Comparison *compared;
static ps2::Frame *mine;                        // for the game's calls, which are plain functions
static bool showMine;
static std::vector<ps2::Record> myRecords;

static uint8_t *myMemory(uint32_t distance)
{
    static const uint32_t end = [] {
#ifdef __APPLE__
        unsigned long size;
        return uint32_t((char *)getsegmentdata(&_mh_execute_header, "__LINKEDIT", &size) - gameMemory);
#else
        return uint32_t(_end - gameMemory);
#endif
    }();
    return distance && distance < end ? (uint8_t *)gameMemory + distance : nullptr;
}

static long addresses = 0;
static uint32_t apart, apart2;                        // how much further the memory for the level's textures is on the PS2
// Says where two lists part; true when they are the same
static bool compare(ps2::Frame &a, const std::vector<ps2::Record> &ra, ps2::Frame &b, const std::vector<ps2::Record> &rb, bool quiet)
{
    int different = 0, pictures = 0;
    if (ra.size() != rb.size())
        printf("records: %zu here, %zu on the PS2\n", ra.size(), rb.size());
    for (size_t i = 0; i < std::min(ra.size(), rb.size()); i++) {
        std::vector<uint32_t> x = a.chain.flat(ra[i].tag), y = b.chain.flat(rb[i].tag);
        // the descriptors of the particles have a pointer in every 16th word, which the VU's program does not read; here it stays 0
        if (ra[i].list == 4 && x.size() == y.size())
            for (size_t k = 74; k < 74 + 32 * 16 && k < y.size(); k += 16)
                if (!x[k] && y[k] >= 0x100000 && y[k] < 0x2000000)
                    y[k] = 0;
        size_t words = 0, first = 0;
        for (size_t k = 0; k < std::min(x.size(), y.size()); k++)
            if (x[k] != y[k] && !words++)
                first = k;
        const bool texture = !ra[i].texture == !rb[i].texture && (!ra[i].texture || !memcmp(a.memory(ra[i].texture), b.memory(rb[i].texture), 4));
        if (words || x.size() != y.size() || ra[i].flags != rb[i].flags || ra[i].list != rb[i].list || !texture)
            if (different++ < (quiet ? 3 : 12)) {
                printf("record %zu, list %d/%d flags %x/%x%s: %zu/%zu words, %zu differ, first %zu: %08x/%08x\n", i, ra[i].list, rb[i].list, ra[i].flags, rb[i].flags, texture ? "" : " other texture",
                       x.size(), y.size(), words, first, words ? x[first] : 0, words ? y[first] : 0);
                if (getenv("PACKET"))           // the packet around the first difference, on both sides
                    for (size_t k = first > 40 ? first - 40 : 0; k < std::min({first + 24, x.size(), y.size()}); k++)
                        printf("    %5zu: %08x %08x%s\n", k, x[k], y[k], x[k] != y[k] ? " <" : "");
                if (getenv("WORDS"))            // the first ones that differ, and what stands around them
                    for (size_t k = 0, shown = 0; k < std::min(x.size(), y.size()) && shown < 40; k++)
                        if (x[k] != y[k])
                            shown++, printf("    %5zu: %08x %08x   before: %08x %08x %08x\n", k, x[k], y[k], k > 0 ? x[k - 1] : 0, k > 1 ? x[k - 2] : 0, k > 2 ? x[k - 3] : 0);
            }
    }
    for (size_t i = 0; i < std::min(ra.size(), rb.size()); i++)
        if (ra[i].texture && rb[i].texture) {
            const std::vector<uint8_t> x = a.texture(ra[i].texture);
            std::vector<uint8_t> y = b.texture(rb[i].texture);
            // Some pictures use a colour behind the end of their palette, where a pointer lies: an address in the level's memory is a colour then
            for (size_t j = 0; j + 4 <= std::min(x.size(), y.size()); j += 4) {
                uint32_t v, w;
                memcpy(&v, &x[j], 4), memcpy(&w, &y[j], 4);
                if (v != w && (w - v == apart || w - v == apart2))
                    memcpy(&y[j], &v, 4), addresses++;
            }
            size_t k = 0, n = 0;
            for (size_t j = 0; j < std::min(x.size(), y.size()); j++)
                if (x[j] != y[j] && !n++)
                    k = j;
            if ((n || x.size() != y.size()) && pictures++ < 4)
                printf("texture of record %zu, %dx%d flags %x: %zu/%zu bytes, %zu differ, first %#zx\n", i, *(uint16_t *)a.memory(ra[i].texture), *(uint16_t *)(a.memory(ra[i].texture) + 2),
                       *(uint16_t *)(a.memory(ra[i].texture) + 8), x.size(), y.size(), n, k);
            if (n && pictures == 1 && getenv("WORDS"))
                for (size_t j = 0, shown = 0; j + 16 <= std::min(x.size(), y.size()) && shown < 24; j += 16)
                    if (memcmp(&x[j], &y[j], 16)) {
                        shown++, printf("    %5zx:", j);
                        for (const std::vector<uint8_t> *v : {&x, (const std::vector<uint8_t> *)&y}) {
                            for (size_t q = 0; q < 16; q += 4)
                                printf(" %08x", *(const uint32_t *)&(*v)[j + q]);
                            printf(v == &x ? "  |" : "\n");
                        }
                    }
        }
    if (!quiet || different || pictures || ra.size() != rb.size())
        printf("%zu records here, %zu on the PS2, %d differ, %d textures differ\n", ra.size(), rb.size(), different, pictures);
    return !different && !pictures && ra.size() == rb.size();
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IOLBF, 0);
    if (argc < 5 || !disc::open(argv[1]))
        return printf("%s\n", argc < 5 ? "picture <image> <level> <frames> <file.png> [ps2|mac|both]" : disc::problem.c_str()), 1;
    data::function = gameFunction;
    if (!data::load(disc::whole("SLUS_205.65")))
        return printf("%s\n", data::problems[0].c_str()), 1;
    std::string level = argv[2];
    for (int i = 0; const char *n = levelInTable(i); i++)
        if (level.find('_') == std::string::npos && std::string(n).substr(0, level.size() + 1) == level + "_") {
            level = n;
            break;
        }
    const int frames = atoi(argv[3]);
    const std::string file = argv[4], side = argc > 5 ? argv[5] : "ps2";
    const bool onPS2 = side != "mac", onMac = side != "ps2";
    auto adjust = [](ps2::Frame &f) {
        const char *only = getenv("ONLY");
        if (only)
            f.from = atoi(only), f.to = strchr(only, '-') ? atoi(strchr(only, '-') + 1) : f.from;
        f.print = getenv("LIST") != nullptr;
    };

    ps2::Frame here(myMemory);
    adjust(here);
    mine = &here;
    if (onMac) {
        drawingSent = [](int channel, const void *data, int quadwords) { mine->sent(channel, uint32_t((const char *)data - gameMemory), quadwords); };
        drawingLists = [] {
            if (!showMine)
                return;
            RecordSeen r;
            for (int i = 0; seeRecord(i, &r); i++)
                myRecords.push_back({r.tag, r.flags, r.texture, r.list});
        };
        PS2Numbers numbers;
        newGame(level.c_str(), 4, 1234, 1);
    }

    std::unique_ptr<Original> original;
    std::unique_ptr<ps2::Frame> there;
    std::vector<ps2::Record> records;
    bool good = true;
    bool look = false, show = false;                          // only the last frame is really drawn; what stays in the chip is always done
    if (onPS2) {
        original = std::make_unique<Original>("build/port/program.elf");
        Original &ps2 = *original;
        EE &ee = ps2.ee;
        there = std::make_unique<ps2::Frame>([&ee](uint32_t a) { return &ee.at<uint8_t>(a); });
        adjust(*there);
        ps2.draws = true;
        ps2.send = [&](int channel, uint32_t address, int quadwords) { there->sent(channel, address, quadwords); };
        ps2.list = [&] {
            if (!look)
                return;
            const uint32_t heads = ps2.need("drawHead") + (ps2.word("writeBuffer") ^ 1) * 32;
            for (uint32_t list = 0; list < 8; list++)
                for (uint32_t r = ee.at<uint32_t>(ee.at<uint32_t>(heads + 4 * list) + 12); r; r = ee.at<uint32_t>(r + 12))
                    records.push_back({ee.at<uint32_t>(r), ee.at<uint32_t>(r + 4), ee.at<uint32_t>(r + 8), int(list)});
        };
        ps2.start();
        ps2.newGame(level, 4, 1234);
    }

    std::unique_ptr<Comparison> objects;
    if (getenv("EVERY") && onPS2 && onMac) {
        objects = std::make_unique<Comparison>(*original, argv[2]);
        if (!objects->fields.load("build/port/layout.txt"))
            return printf("build/port/layout.txt is missing (port/reference/layout.py)\n"), 1;
        if (objects->differences(0))
            return printf("%s: the objects differ from the start\n", argv[2]), 1;
        compared = objects.get();
        DrawState s;
        seeDrawing(&s);
        apart = original->ee.at<uint32_t>(original->word("world") + 0x7C) - s.pages;
        apart2 = original->ee.at<uint32_t>(original->need("texturePageLoc") + 9 * 4) - s.alwaysLoaded;
        seedOfAddress = [](const void *p) { return compared->seedOf(p); };
    }
    for (int frame = 0; frame <= frames; frame++) {
        const bool every = getenv("EVERY") && onPS2 && onMac;
        show = frame == frames;                 // the list of a frame is drawn when the next one begins
        look = showMine = show || every;
        myRecords.clear(), records.clear();
        PadBytes pad = {0, 128, 128, 128, 128, 0, 0};
        if (getenv("WALK") && frame > 30)
            pad.leftY = 0;
        const bool fight = getenv("FIGHT") && frame > 20 && !show;
        if (fight) {
            const int turn = frame % 60;
            pad.buttons = turn < 30 ? (frame / 6 % 2 ? 0x40 : 0) : turn < 40 ? (frame / 3 % 2 ? 0x10 : 0x80) : turn < 50 ? (frame / 4 % 2 ? 0x0100 << (frame / 60 % 8) : 0) : 0;
        }
        const bool say = !show && (frame % 20 == 0 || frame == frames - 1);
        // both begin the frame, which hands the last one's list over; then the lists are compared, before anything they point at changes
        if (onMac) {
            PS2Numbers numbers;
            beginDrawnFrame();
        }
        if (onPS2)
            original->call("engineFrameStart__FUib", {original->word("coreClearColor"), 0});
        if (every && frame && !compare(here, myRecords, *there, records, true)) {
            printf("the list of frame %d differs\n", frame - 1);
            good = false;
            if (!getenv("GO"))
                return 1;
        }
        if (show)
            break;
        DrawState s;
        if (fight && frame % 60 == 21 && onMac && onPS2) {
            PS2Numbers numbers;
            Spot spot;
            if (nextFight(&spot, unsigned(frame / 60)))
                movePlayer(&spot), original->movePlayer(spot.x, spot.y, spot.z, spot.hp, spot.heading);
        }
        if (onMac) {
            PS2Numbers numbers;
            drawnFrame(&pad);
            seeDrawing(&s);
            if (say)
                printf("frame %d here:       %u bytes in the list, textures %s\n", frame, s.listBytes, s.texturesLoading ? "loading" : "ready");
        }
        if (onPS2) {
            Original &ps2 = *original;
            ps2.play(&pad);
            ps2.call("animFrame__Fv", {});
            ps2.draw();
            ps2.word("drawFrameNm")++;
            if (ps2.ee.error)
                return printf("the original stopped in %s: %s at %08x\n", ps2.step.c_str(), ps2.ee.error, ps2.ee.last), 1;
            if (every && (s.random != ps2.word("eRandState") || s.syncRandom != ps2.word("syncRandState") || s.asyncRandom != ps2.word("asyncRandState")))
                printf("frame %d: other random numbers\n", frame);
            if (every && objects->differences(unsigned(frame)))
                printf("frame %d: the objects are different\n", frame), good = false;
            if (say)
                printf("frame %d on the PS2: %u bytes in the list, textures %s\n", frame, ps2.word("glistp") - ps2.word("gstart"), ps2.word("texturesAreLoading") ? "loading" : "ready");
        }
    }
    if (onPS2 && onMac)
        good &= compare(here, myRecords, *there, records, false);
    if (onMac) {
        DrawState s;
        seeDrawing(&s);
        here.draw(myRecords, (const uint8_t *)devicePlace(0x1100C000), s.texturePlace);
        here.report((level + " here").c_str());
        good &= here.save(file.c_str());
    }
    if (onPS2) {
        there->draw(records, &original->ee.at<uint8_t>(0x1100C000), uint16_t(original->word("textureBufferStartAddress")));
        there->report((level + " on the PS2").c_str());
        good &= there->save((onMac ? file.substr(0, file.rfind('.')) + "-ps2.png" : file).c_str());
    }
    if (onPS2 && onMac && !addresses) {         // and what they show, with what does not come through a list: constants, light, textures' places
        const std::vector<uint8_t> x = here.gs.picture(0, 20, 2, 1280, 448), y = there->gs.picture(0, 20, 2, 1280, 448);
        size_t n = 0;
        for (size_t k = 0; k < x.size(); k += 4)
            n += memcmp(&x[k], &y[k], 4) != 0;
        if (n)
            printf("%zu pixels of the picture differ\n", n), good = false;
    }
    if (onPS2 && onMac)
        printf("%s: %s; %ld pixels of textures show an address\n", level.c_str(), good ? "the lists are the same" : "DIFFERENT", addresses);
    return !good;
}
