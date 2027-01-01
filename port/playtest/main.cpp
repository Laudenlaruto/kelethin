// A new game in a level, played for some frames by the game's code here and by the PS2's own instructions (port/ee), with the same controller. After every frame all objects, the
// player's record and both generators of random numbers are compared; it stops at the first difference.
//   playtest <image> <level> [frames] [random number]        LIST=1 prints the creatures after the last frame, STILL=1 leaves the controller alone, FIGHT=1 puts the player in front of an enemy every 150 frames, MISTAKE=n spoils frame n
#include "compare.h"
#include "playtest.h"
#include "../data/data.h"
#include "../data/functions.h"
#include "../platform/disc.h"
#include "../platform/platform.h"
#include "../reference/original.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

// What the player does: stands, walks some way, hits, in turns that depend on the random number.
static PadBytes controller(unsigned frame, unsigned random)
{
    PadBytes p = {0, 128, 128, 128, 128, 0, 0};
    if (getenv("STILL") || frame < 30)
        return p;
    if (getenv("FIGHT")) {
        p.buttons = frame % 150 < 5 ? 0 : (frame / 8) % 2 ? 0x40 : 0;           // blow after blow
        if (frame % 300 > 250)
            p.buttons = (frame / 8) % 2 ? 0x10 : 0x80;                          // and what the other buttons do
        return p;
    }
    unsigned turn = frame / 40, r = (turn * 2654435761u) ^ (random * 40503u);
    r ^= r >> 15;
    static const uint8_t way[8][2] = {{128, 0}, {218, 38}, {255, 128}, {218, 218}, {128, 255}, {38, 218}, {0, 128}, {38, 38}};
    if (r & 3)
        p.leftX = way[r >> 4 & 7][0], p.leftY = way[r >> 4 & 7][1];
    if ((r >> 8 & 3) == 0 && frame % 12 < 6)
        p.buttons = 0x40;                       // the cross: a blow
    if ((r >> 8 & 15) == 5 && frame % 40 < 3)
        p.buttons = 0x20;
    return p;
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IOLBF, 0);
    if (argc < 3 || !disc::open(argv[1]))
        return printf("%s\n", argc < 3 ? "playtest <image> <level> [frames] [random number]" : disc::problem.c_str()), 1;
    data::function = gameFunction;
    if (!data::load(disc::whole("SLUS_205.65")))
        return printf("%s\n", data::problems[0].c_str()), 1;
    std::string level = argv[2];
    const unsigned frames = argc > 3 ? unsigned(atoi(argv[3])) : 300, random = argc > 4 ? unsigned(atoi(argv[4])) : 1234;
    for (int i = 0; const char *n = levelInTable(i); i++)       // the first entrance, where there are some
        if (level.find('_') == std::string::npos && std::string(n).substr(0, level.size() + 1) == level + "_") {
            level = n;
            break;
        }
    const int race = int(random % 10);

    // the start, on both sides
    {
        PS2Numbers numbers;
        newGame(level.c_str(), race, random);
    }
    Original ps2("build/port/program.elf");
    EE &ee = ps2.ee;
    auto word = [&](const char *n) -> uint32_t & { return ee.at<uint32_t>(ps2.need(n)); };
    auto failed = [&](const char *when) {
        if (ee.error)
            printf("%-12s the reference stopped %s in %s: %s at %08x\n", argv[2], when, ps2.step.c_str(), ee.error, ee.last);
        return ee.error != nullptr;
    };
    ps2.start();
    ps2.newGame(level, race, random);
    const uint32_t PAD = 0x3E21300, LIST = Original::LIST;
    if (failed("at the start"))
        return 1;

    Comparison compare(ps2, argv[2]);
    if (!compare.fields.load("build/port/layout.txt"))
        return printf("build/port/layout.txt is missing (port/reference/layout.py)\n"), 1;
    for (unsigned frame = 0; frame <= frames; frame++) {
        if (frame) {                            // frame 0: what the start has made
            PadBytes pad = controller(frame, random);
            Spot spot;
            bool go = false;
            if (getenv("FIGHT") && frame % 150 == 30) {
                PS2Numbers numbers;
                go = nextFight(&spot, frame / 150 + random % 7);
                if (go)
                    movePlayer(&spot);
            }
            if (go) {
                ps2.movePlayer(spot.x, spot.y, spot.z, spot.hp, spot.heading);
            }
            {
                PS2Numbers numbers;
                gameFrame(&pad);
            }
            memcpy(&ee.at<PadBytes>(PAD), &pad, sizeof pad);
            word("gstart") = word("glistp") = LIST;
            ps2.call("padProcessData__FP3padP18padUnprocessedDataP12padStateData", {ps2.need("pad"), PAD, ps2.need("stateData")});
            ps2.call("coreGameStep__Fii", {1, 0});
            ps2.call("animFrame__Fv", {});
            ps2.call("cdProcess__Fv", {});
            word("drawFrameNm")++;
            char when[40];
            snprintf(when, sizeof when, "in frame %u", frame);
            if (failed(when))
                return 1;
        }
        if (getenv("EXPERIENCE")) {              // what the player has, here and there
            static int before = 0;
            int mine, size = 0;
            memcpy(&mine, playerRecord(&size) + 0x5C, 4);
            if (mine != before)
                printf("frame %u: experience %d here, %d by the original's own code (+%d)\n", frame, mine, ee.at<int>(ps2.need("player") + 0x5C), mine - before), fflush(stdout), before = mine;
        }
        if (const int different = compare.differences(frame)) {
            printf("%-12s different in frame %u: %d places of %zu objects\n", argv[2], frame, different, compare.here.size());
            return 1;
        }
    }
    if (getenv("LIST"))
        for (const std::string &s : compare.here)
            if (s.find(" hp ") != std::string::npos)
                printf("  %s\n", s.c_str());
    for (auto &[kind, n] : compare.unknown)
        printf("  %s is not in the list of members\n", kind.c_str());
    printf("%-12s %4u frames, %4zu objects, %3d creatures, %3d hits, %2d deaths, %2d on the player, %3d new objects, %5.1f million members: the same\n", argv[2], frames, compare.here.size(), compare.creatures, compare.hits, compare.deaths, compare.playerHits, compare.made, double(compare.fields.compared()) / 1e6);
    return 0;
}
