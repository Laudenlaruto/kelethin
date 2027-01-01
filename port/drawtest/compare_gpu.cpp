// The port's renderer beside the exact one: plays a level here, draws the last frame with both, and says how far they are apart.
//   gpu <image> <level> <frames> <file.png> [height]     height: of the graphics card's picture (448 is the PS2's); FIGHT=1 as in picture
#include "../data/data.h"
#include "../data/functions.h"
#include "../graphics/frame.h"
#include "../platform/disc.h"
#include "../platform/drawing.h"
#include "../platform/platform.h"
#include "../playtest/playtest.h"
#include "../reference/start.h"
#include "../render/gpu.h"
#include "../render/programs.h"

#include <SDL3/SDL.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>

extern char *gameMemory;
static render::Gpu *gpu;
static ps2::Frame *exact;
static std::vector<ps2::Record> records;
static double now() { return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

int main(int argc, char **argv)
{
    if (argc < 5 || !disc::open(argv[1]))
        return 1;
    data::function = gameFunction;
    data::load(disc::whole("SLUS_205.65"));
    std::string level = argv[2], problem;
    for (int i = 0; const char *n = levelInTable(i); i++)
        if (level.find('_') == std::string::npos && std::string(n).substr(0, level.size() + 1) == level + "_") {
            level = n;
            break;
        }
    const int frames = atoi(argv[3]), height = argc > 5 ? atoi(argv[5]) : 448, width = height == 448 ? 1280 : height * 4 / 3;
    SDL_Init(SDL_INIT_VIDEO);
    auto card = render::Gpu::open(nullptr, width, height, &problem);
    if (!card)
        return printf("%s\n", problem.c_str()), 1;
    gpu = card.get();
    auto memory = [](uint32_t a) { return a ? (uint8_t *)gameMemory + a : nullptr; };
    gpu->memory = memory;
    ps2::Frame f(memory);
    f.chain.native = render::program;
    exact = &f;
    drawingSent = [](int channel, const void *data, int quadwords) {
        const uint32_t at = uint32_t((const char *)data - gameMemory);
        exact->sent(channel, at, quadwords), gpu->sent(channel, at, quadwords);
    };
    drawingLists = [] {
        records.clear();
        RecordSeen r;
        for (int i = 0; seeRecord(i, &r); i++)
            records.push_back({r.tag, r.flags, r.texture, r.list});
    };
    PS2Numbers numbers;
    newGame(level.c_str(), 4, 1234, 1);
    double spent = 0, most = 0;
    for (int i = 0; i <= frames; i++) {
        beginDrawnFrame();
        if (i) {
            DrawState s;
            seeDrawing(&s);
            const uint8_t *vu = (const uint8_t *)devicePlace(0x1100C000);
            if (i == frames)
                f.draw(records, vu, s.texturePlace);
            const double t = now();
            gpu->draw(records, vu, s.texturePlace);
            gpu->finish();
            const double took = now() - t;
            if (i > frames / 2)
                spent += took / (frames - frames / 2), most = std::max(most, took);
        }
        if (i == frames)
            break;
        PadBytes pad = {0, 128, 128, 128, 128, 0, 0};
        if (getenv("FIGHT") && i > 20) {
            const int turn = i % 60;
            Spot spot;
            if (turn == 21 && nextFight(&spot, unsigned(i / 60)))
                movePlayer(&spot);
            pad.buttons = turn < 30 ? (i / 6 % 2 ? 0x40 : 0) : 0;
        }
        drawnFrame(&pad);
    }
    const std::vector<uint8_t> mine = gpu->picture();
    std::vector<uint8_t> small(640 * 448 * 4), small2(640 * 448 * 4);
    if (height == 448) {
        const std::vector<uint8_t> wide = f.gs.picture(0, 20, 2, 1280, 448);
        double sum = 0;
        long far = 0;
        for (size_t y = 0; y < 448; y++)
            for (size_t x = 0; x < 640; x++)
                for (size_t c = 0; c < 4; c++) {
                    const size_t a = (y * 1280 + 2 * x) * 4 + c, o = (y * 640 + x) * 4 + c;
                    small[o] = c == 3 ? 255 : uint8_t((wide[a] + wide[a + 4]) / 2), small2[o] = c == 3 ? 255 : uint8_t((mine[a] + mine[a + 4]) / 2);
                    const int d = abs(int(small[o]) - int(small2[o]));
                    sum += d, far += d > 40;
                }
        printf("%-12s %6ld triangles, %4ld draws, %3ld textures: %5.2f ms a frame (at most %5.1f), average difference %.2f of 255, %.2f %% of the values far off\n", argv[2], gpu->counts.triangles, gpu->counts.draws,
               gpu->counts.textures, spent, most, sum / (640 * 448 * 3), double(far) * 100 / (640 * 448 * 3));
        const std::string file = argv[4], exactFile = file.substr(0, file.rfind('.')) + "-exact.png";
        return !(ps2::png(argv[4], small2, 640, 448) && ps2::png(exactFile.c_str(), small, 640, 448));
    }
    printf("%-12s %6ld triangles, %4ld draws, %3ld textures: %5.2f ms a frame (at most %5.1f)\n", argv[2], gpu->counts.triangles, gpu->counts.draws, gpu->counts.textures, spent, most);
    return !ps2::png(argv[4], mine, width, height);
}
