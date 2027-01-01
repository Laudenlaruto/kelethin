// What the game asks of its graphics chip: plays levels here and counts the drawing states of every primitive, and measures what a frame costs.
//   census <image> <level> <frames>       prints "state <what> <count>" lines; FIGHT=1 as in picture
#include "../data/data.h"
#include "../data/functions.h"
#include "../graphics/frame.h"
#include "../platform/disc.h"
#include "../platform/drawing.h"
#include "../platform/platform.h"
#include "../playtest/playtest.h"
#include "../reference/start.h"
#include "../render/programs.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>

extern char *gameMemory;
static ps2::Frame *frame;
static std::vector<ps2::Record> records;
static double now() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

int main(int argc, char **argv)
{
    if (argc < 4 || !disc::open(argv[1]))
        return 1;
    data::function = gameFunction;
    data::load(disc::whole("SLUS_205.65"));
    std::string level = argv[2];
    for (int i = 0; const char *n = levelInTable(i); i++)
        if (level.find('_') == std::string::npos && std::string(n).substr(0, level.size() + 1) == level + "_") {
            level = n;
            break;
        }
    ps2::Frame f([](uint32_t a) { return a ? (uint8_t *)gameMemory + a : nullptr; });
    frame = &f;
    if (!getenv("SLOW"))
        f.chain.native = render::program;
    render::check = getenv("CHECK") != nullptr;
    std::map<std::string, long> states;
    auto field = [](uint64_t v, int at, int bits) { return unsigned(v >> at & ((1ull << bits) - 1)); };
    bool count = true;
    long primitives = 0;
    f.gs.primitive = [&](const ps2::Vertex *, int n) {
        primitives++;
        if (!count)
            return;
        const uint64_t *r = f.gs.reg, mode = (r[0] & 7) | ((r[0x1A] & 1 ? r[0] : r[0x1B]) & 0x7F8);
        const int c = field(mode, 9, 1);
        char t[300];
        auto add = [&](const char *what) { states[std::string(what) + " " + t]++; };
        snprintf(t, sizeof t, "%d a%u b%u c%u d%u fix%u", field(mode, 6, 1), field(r[0x42 + c], 0, 2), field(r[0x42 + c], 2, 2), field(r[0x42 + c], 4, 2), field(r[0x42 + c], 6, 2), field(r[0x42 + c], 4, 2) == 2 ? field(r[0x42 + c], 32, 8) : 0);
        if (field(mode, 6, 1)) add("blend");
        snprintf(t, sizeof t, "ate%u atst%u aref%u afail%u date%u datm%u zte%u ztst%u zmsk%u", field(r[0x47 + c], 0, 1), field(r[0x47 + c], 1, 3), field(r[0x47 + c], 4, 8), field(r[0x47 + c], 12, 2), field(r[0x47 + c], 14, 1), field(r[0x47 + c], 15, 1), field(r[0x47 + c], 16, 1), field(r[0x47 + c], 17, 2), field(r[0x4E + c], 32, 1));
        add("test");
        snprintf(t, sizeof t, "fbp%u fbw%u psm%x mask%08x zbp%u zpsm%x", field(r[0x4C + c], 0, 9), field(r[0x4C + c], 16, 6), field(r[0x4C + c], 24, 6), unsigned(r[0x4C + c] >> 32), field(r[0x4E + c], 0, 9), field(r[0x4E + c], 24, 4));
        add("target");
        if (field(mode, 4, 1)) {
            const uint64_t x = r[6 + c];
            snprintf(t, sizeof t, "tbp%x tbw%u psm%x %ux%u tcc%u tfx%u cbp%x cpsm%x", field(x, 0, 14), field(x, 14, 6), field(x, 20, 6), 1 << field(x, 26, 4), 1 << field(x, 30, 4), field(x, 34, 1), field(x, 35, 2), field(x, 37, 14), field(x, 51, 4));
            add("texture");
            snprintf(t, sizeof t, "wms%u wmt%u mag%u min%u texa%llx", field(r[8 + c], 0, 2), field(r[8 + c], 2, 2), field(r[0x14 + c], 5, 1), field(r[0x14 + c], 6, 3), (unsigned long long)r[0x3B]);
            add("sampler");
        }
        snprintf(t, sizeof t, "type%d iip%u tme%u fge%u abe%u fst%u pabe%u clamp%u dither%u fba%u scan%u n%d", int(mode & 7), field(mode, 3, 1), field(mode, 4, 1), field(mode, 5, 1), field(mode, 6, 1), field(mode, 8, 1), unsigned(r[0x49]), unsigned(r[0x46]), unsigned(r[0x45]), unsigned(r[0x4A + c]), unsigned(r[0x22]), n);
        add("mode");
    };
    drawingSent = [](int channel, const void *data, int quadwords) { frame->sent(channel, uint32_t((const char *)data - gameMemory), quadwords); };
    drawingLists = [] {
        records.clear();
        RecordSeen r;
        for (int i = 0; seeRecord(i, &r); i++)
            records.push_back({r.tag, r.flags, r.texture, r.list});
    };
    PS2Numbers numbers;
    newGame(level.c_str(), 4, 1234, 1);
    const int frames = atoi(argv[3]);
    double game = 0, light = 0, full = 0;
    long drawn = 0;
    for (int i = 0; i <= frames; i++) {
        double t = now();
        beginDrawnFrame();
        game += now() - t;
        if (i) {
            DrawState s;
            seeDrawing(&s);
            // every tenth frame: once counted, once without drawing, once drawn
            if (i % 10 == 0) {
                f.gs.draws = false, count = true;
                f.draw(records, (const uint8_t *)devicePlace(0x1100C000), s.texturePlace);
                count = false, primitives = 0, t = now();
                f.draw(records, (const uint8_t *)devicePlace(0x1100C000), s.texturePlace);
                light += now() - t, t = now();
                f.gs.draws = true;
                f.draw(records, (const uint8_t *)devicePlace(0x1100C000), s.texturePlace);
                full += now() - t, drawn++;
            }
        }
        PadBytes pad = {0, 128, 128, 128, 128, 0, 0};
        if (getenv("FIGHT") && i > 20) {
            const int turn = i % 60;
            Spot spot;
            if (turn == 21 && nextFight(&spot, unsigned(i / 60)))
                movePlayer(&spot);
            pad.buttons = turn < 30 ? (i / 6 % 2 ? 0x40 : 0) : turn < 40 ? (i / 3 % 2 ? 0x10 : 0x80) : turn < 50 ? (i / 4 % 2 ? 0x0100 << (i / 60 % 8) : 0) : 0;
        }
        t = now();
        drawnFrame(&pad);
        game += now() - t;
    }
    printf("time %s: the game %.2f ms a frame, its lists %.1f ms without drawing (%ld primitives), %.1f ms drawn\n", argv[2], game / frames, light / double(drawn), primitives, full / double(drawn));
    if (render::check)
        printf("programs %s: %ld done here, %ld left to the interpreter, %ld wrong\n", argv[2], render::done, render::left, render::wrong);
    for (auto &[s, n] : states)
        printf("state %s: %ld\n", s.c_str(), n);
}
