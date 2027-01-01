// The fine detail of an upscaler's picture on the game's own: mix GAME UPSCALED OUT STRENGTH [names...]      (folders; names from the standard input when there are none)
// An upscaler also changes colours and shapes. Of its picture only what is finer than the game's pixels is taken, in this strength (1: all of it): made small again, the result is the
// game's texture. The transparency is the game's alone.
#include <SDL3/SDL.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace {
struct Image {
    int w = 0, h = 0;
    std::vector<float> p;       // four to a pixel
    float *at(int x, int y) { return &p[size_t(std::clamp(y, 0, h - 1) * w + std::clamp(x, 0, w - 1)) * 4]; }
};

Image load(const std::string &name)
{
    Image i;
    SDL_Surface *s = SDL_LoadPNG(name.c_str()), *c = s ? SDL_ConvertSurface(s, SDL_PIXELFORMAT_RGBA32) : nullptr;
    if (c) {
        i.w = c->w, i.h = c->h, i.p.resize(size_t(c->w * c->h) * 4);
        for (int y = 0; y < c->h; y++)
            for (int x = 0; x < c->w * 4; x++)
                i.p[size_t(y * c->w * 4 + x)] = ((const uint8_t *)c->pixels)[y * c->pitch + x];
    }
    SDL_DestroySurface(c), SDL_DestroySurface(s);
    return i;
}

Image smaller(Image &i, int n)
{
    Image o{i.w / n, i.h / n, std::vector<float>(size_t(i.w / n * (i.h / n)) * 4)};
    for (int y = 0; y < o.h * n; y++)
        for (int x = 0; x < o.w * n; x++)
            for (int c = 0; c < 4; c++)
                o.at(x / n, y / n)[c] += i.at(x, y)[c] / float(n * n);
    return o;
}

// Catmull and Rom's curve through the pixels
Image larger(Image &i, int n)
{
    auto one = [n](Image &from, bool down) {
        Image o;
        o.w = down ? from.w : from.w * n, o.h = down ? from.h * n : from.h;
        o.p.resize(size_t(o.w * o.h) * 4);
        for (int y = 0; y < o.h; y++)
            for (int x = 0; x < o.w; x++) {
                const float at = (float(down ? y : x) + 0.5f) / float(n) - 0.5f, t = at - std::floor(at);
                const int k = int(std::floor(at));
                const float f[4] = {((-0.5f * t + 1) * t - 0.5f) * t, (1.5f * t - 2.5f) * t * t + 1, ((-1.5f * t + 2) * t + 0.5f) * t, (0.5f * t - 0.5f) * t * t};
                for (int j = 0; j < 4; j++) {
                    const float *p = down ? from.at(x, k - 1 + j) : from.at(k - 1 + j, y);
                    for (int c = 0; c < 4; c++)
                        o.at(x, y)[c] += f[j] * p[c];
                }
            }
        return o;
    };
    Image wide = one(i, false);
    return one(wide, true);
}
}  // namespace

int main(int n, char **v)
{
    if (n < 5)
        return fprintf(stderr, "mix GAME UPSCALED OUT STRENGTH [names...]\n"), 2;
    const std::string game = v[1], upscaled = v[2], out = v[3];
    const float strength = float(atof(v[4]));
    std::vector<std::string> names(v + 5, v + n);
    if (names.empty())
        for (std::string l; std::getline(std::cin, l);)
            names.push_back(l);
    std::atomic<size_t> next{0};
    std::atomic<int> made{0}, bad{0};
    std::vector<std::thread> threads;
    for (unsigned k = 0; k < std::max(1u, std::thread::hardware_concurrency() / 2); k++)
        threads.emplace_back([&] {
            for (size_t at; (at = next++) < names.size();) {
                Image a = load(game + "/" + names[at]), b = load(upscaled + "/" + names[at]);
                const int times = a.w ? b.w / a.w : 0;
                if (times < 2 || b.w != a.w * times || b.h != a.h * times) {
                    bad++, fprintf(stderr, "%s: no two pictures that belong together\n", names[at].c_str());
                    continue;
                }
                Image plain = larger(a, times), coarse = smaller(b, times), rest = larger(coarse, times);
                std::vector<uint8_t> o(b.p.size());
                for (int y = 0; y < b.h; y++)
                    for (int x = 0; x < b.w; x++)
                        for (int c = 0; c < 4; c++) {
                            const float f = plain.at(x, y)[c] + (c < 3 ? strength * (b.at(x, y)[c] - rest.at(x, y)[c]) : 0);
                            o[size_t(y * b.w + x) * 4 + size_t(c)] = uint8_t(std::clamp(f + 0.5f, 0.0f, 255.0f));
                        }
                SDL_Surface *s = SDL_CreateSurfaceFrom(b.w, b.h, SDL_PIXELFORMAT_RGBA32, o.data(), b.w * 4);
                // under another name first: the game may be looking for it at this moment
                const std::string to = out + "/" + names[at], part = to + ".part";
                if (SDL_SavePNG(s, part.c_str()) && !rename(part.c_str(), to.c_str()))
                    made++;
                else
                    bad++, fprintf(stderr, "%s: %s\n", to.c_str(), SDL_GetError());
                SDL_DestroySurface(s);
            }
        });
    for (auto &t : threads)
        t.join();
    printf("%d textures made, %d not\n", made.load(), bad.load());
    return bad > 0;
}
