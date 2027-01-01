// A level with its objects and scripts, loaded by the game's code here and by the PS2's own instructions (port/ee), and the objects compared.
//   objecttest <image> <level> [random number]        "levels" lists them, LIST=1 prints the objects, MISTAKE=1 changes one, to see that the test notices
#include "objecttest.h"
#include "../data/data.h"
#include "../data/functions.h"
#include "../reference/original.h"
#include "../platform/disc.h"
#include "../platform/platform.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>
#include <unistd.h>

static std::vector<std::string> here;
static std::vector<void *> objects;

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IOLBF, 0);
    if (argc < 3 || !disc::open(argv[1]))
        return printf("%s\n", argc < 3 ? "objecttest <image> <level> [random number]" : disc::problem.c_str()), 1;
    data::function = gameFunction;
    if (!data::load(disc::whole("SLUS_205.65")))
        return printf("%s\n", data::problems[0].c_str()), 1;
    const std::string level = argv[2];
    if (level == "levels") {                                    // their names, for run.sh
        std::set<std::string> names;
        for (int layer = 0; layer < 2; layer++)
            for (std::string n : disc::list("\\BG\\DATA", layer))
                if (n.size() > 4 && n.substr(n.size() - 4) == ".GOB") {
                    n.resize(n.size() - 4);
                    for (char &c : n)
                        c = char(tolower(c));
                    names.insert(n);
                }
        for (const std::string &n : names)
            printf("%s\n", n.c_str());
        fflush(stdout);
        _exit(0);
    }
    const unsigned random = argc > 3 ? unsigned(atoi(argv[3])) : 1234;
    std::string entrance;
    for (int i = 0; const char *n = levelInTable(i); i++)
        if (entrance.empty() && std::string(n).substr(0, level.size() + 1) == level + "_")
            entrance = n + level.size() + 1;

    // here
    unsigned a, b;
    {
        PS2Numbers numbers;
        loadLevel(level.c_str(), entrance.c_str(), random);
        randomStates(&a, &b);
        visitObjects([](const ObjectSeen *o) {
            std::string s = objectLine(o->type, o->name ? o->name : "-", o->pos, o->radius, o->height, o->flags, o->heading, o->seed, o->c28, o->c29);
            for (char **t = o->tags; t && *t; t++)
                s += std::string(" |") + *t;
            here.push_back(s);
            objects.push_back(o->object);
        });
    }

    // the PS2
    Original ps2(getenv("ELF") ? getenv("ELF") : "build/port/program.elf");
    EE &ee = ps2.ee;
    auto need = [&](const char *n) { return ps2.need(n); };
    ps2.start();
    uint32_t name = need("levelName");
    strcpy(&ee.at<char>(name + 0x51), level.c_str());
    strcpy(&ee.at<char>(name + 0xA1), entrance.c_str());
    ee.at<signed char>(name + 0xF1) = -1;
    strcpy(&ee.at<char>(need("engineCurrentLevelName")), level.c_str());
    ee.at<int>(need("nmPlayers")) = 1;
    ee.at<char>(need("coreLoadingScreenRunning")) = 1;
    ee.at<uint32_t>(need("eRandState")) = ee.at<uint32_t>(need("syncRandState")) = random;
    ee.at<uint32_t>(need("gstart")) = ee.at<uint32_t>(need("glistp")) = 0x1EC0000;
    ps2.call("gameLoadWorld__FPc", {name + 0x51});
    if (ee.error)
        return printf("%-9s the reference stopped in %s: %s at %08x, after %llu instructions; here %zu objects\n", level.c_str(), ps2.step.c_str(), ee.error, ee.last, (unsigned long long)ps2.total, here.size()), 1;

    std::vector<uint32_t> places = ps2.objects();
    std::vector<std::string> there;
    for (uint32_t o : places)
        there.push_back(ps2.line(o));

    if (getenv("MISTAKE") && !here.empty())
        here[here.size() / 2].back() ^= 1;
    if (getenv("LIST"))
        for (const std::string &s : here)
            printf("  %s\n", s.c_str());
    int different = 0;
    for (size_t k = 0; k < std::max(here.size(), there.size()); k++) {
        std::string x = k < here.size() ? here[k] : "nothing", y = k < there.size() ? there[k] : "nothing";
        if (x != y && different++ < (getenv("ALL") ? 1000 : 2))
            printf("  %s object %zu\n    here    %s\n    the PS2 %s\n", level.c_str(), k, x.substr(0, 330).c_str(), y.substr(0, 330).c_str());
    }
    // the creatures in a few poses
    int poses = 0, bones = 0, wrong = 0, kept = 0;
    for (size_t k = 0; k < objects.size() && !different; k++) {
        const uint32_t animation = places[k] + 0x120;
        if (!(ee.at<int>(places[k] + 0xC) & 0x20) || !ee.at<char>(animation + 4))
            continue;
        // the game keeps only so many animations unpacked, and looks for a free place forever when more must stay (0x4800)
        if ((ee.at<short>(animation + 8 + 0x1C) & 0x4800) && ++kept > 20)
            continue;
        for (float seconds : {0.0f, 0.13f, 0.4f}) {
            const short *rows = nullptr;
            int n;
            {
                PS2Numbers numbers;
                n = pose(objects[k], seconds, &rows);
            }
            uint64_t in[2] = {animation, 0};
            const uint64_t advance[4] = {animation, 0x1E21000, 0x1E21010, 0x1E21020};
            ee.call(need("animAdvanceAnimationTime__FP14AnimationStatefP6Point3P6Point2Ps"), advance, 4, &seconds, 1);
            if (!ee.error)
                ee.call(need("evaluateAnimation__FP14AnimationStateb"), in, 2, nullptr, 0);
            if (ee.error)
                return printf("%-9s the reference stopped in the pose of %s: %s at %08x\n", level.c_str(), here[k].substr(0, 40).c_str(), ee.error, ee.last), 1;
            const uint32_t at = ee.at<uint32_t>(animation);
            const int m = at ? ee.at<short>(at + 8) : 0;
            poses += n > 0, bones += n;
            if (n != m || (n && memcmp(rows, &ee.at<short>(at + 0x10), size_t(n) * 24))) {
                if (getenv("ALL") && n == m) {
                    int numbers = 0, most = 0, first = -1;
                    for (int i = 0; i < n * 12; i++)
                        if (int d = std::abs(rows[i] - ee.at<short>(at + 0x10 + 2 * uint32_t(i))))
                            numbers++, most = std::max(most, d), first = first < 0 ? i : first;
                    printf("    %d numbers, by up to %d, the first in bone %d, number %d: %d, the PS2 %d; slots %d\n", numbers, most, first / 12, first % 12, rows[first], ee.at<short>(at + 0x10 + 2 * uint32_t(first)),
                           ee.at<char>(animation + 4));
                }
                if (wrong++ < (getenv("ALL") ? 1000 : 2))
                    printf("  %s: another pose after %g seconds, %s; %d bones, the PS2 %d\n", level.c_str(), seconds, here[k].substr(0, 40).c_str(), n, m);
            }
        }
    }
    unsigned c = ee.at<uint32_t>(need("eRandState")), d = ee.at<uint32_t>(need("syncRandState"));
    bool same = !different && !wrong && a == c && b == d;
    printf("%-9s %4zu objects, %4d poses, %5d bones: %s", level.c_str(), there.size(), poses, bones, same ? "the same\n" : "");
    if (!same)
        printf("%d objects and %d poses differ, random numbers %08x %08x, the PS2 %08x %08x\n", different, wrong, a, b, c, d);
    return !same;
}
