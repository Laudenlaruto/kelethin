// Pictures with transparency for the program's own menus: letters, soft shadows and light around them, strokes that swell and taper, leaves.
#pragma once
#include "letters.h"

#include <algorithm>
#include <cstdint>
#include <vector>

struct Color { float r, g, b, a = 1; };         // as it is shown
struct Light { float r, g, b; };                // as it adds up: twice the number is twice the light
inline Light operator+(Light a, Light b) { return {a.r + b.r, a.g + b.g, a.b + b.b}; }
inline Light operator*(Light a, float k) { return {a.r * k, a.g * k, a.b * k}; }
inline Light between(Light a, Light b, float t) { return a * (1 - t) + b * t; }
Light light(unsigned hex);                      // 0xRRGGBB
Color shown(Light c, float a = 1);              // with the same curve as the night behind the menu

struct Canvas {
    int left = 0, top = 0, width = 0, height = 0;       // a piece of a larger picture may begin anywhere
    std::vector<uint8_t> pixels;                // RGBA, not multiplied by the transparency

    void begin(int w, int h);                   // all clear
    void begin(const Mask &like);
    void put(int x, int y, Color c, float cover)
    {
        uint8_t *p = &pixels[(size_t(y - top) * size_t(width) + size_t(x - left)) * 4];
        const float a = std::clamp(c.a * cover, 0.0f, 1.0f);
        if (a <= 0)
            return;
        if (!p[3]) {
            p[0] = uint8_t(c.r * 255 + 0.5f), p[1] = uint8_t(c.g * 255 + 0.5f), p[2] = uint8_t(c.b * 255 + 0.5f), p[3] = uint8_t(a * 255 + 0.5f);
            return;
        }
        const float there = float(p[3]) / 255 * (1 - a), all = a + there;
        const float k = 255 * a / all, l = there / all;
        p[0] = uint8_t(c.r * k + float(p[0]) * l + 0.5f), p[1] = uint8_t(c.g * k + float(p[1]) * l + 0.5f), p[2] = uint8_t(c.b * k + float(p[2]) * l + 0.5f), p[3] = uint8_t(all * 255 + 0.5f);
    }
    // what the mask covers, in a color for each place. Thin strokes would look too thin on a dark ground without a little more cover
    template <class F> void lay(const Mask &m, F color)
    {
        for (int y = std::max(m.top, top); y < std::min(m.top + m.height, top + height); y++)
            for (int x = std::max(m.left, left); x < std::min(m.left + m.width, left + width); x++)
                if (const float c = m.at(x, y); c > 0.004f)
                    put(x, y, color(x, y), stronger(c));
    }
    void shade(const Mask &soft, float strength);               // darkens
    void glow(const Mask &soft, Light c, float strength);       // adds light, as far as a picture that lies over another can
    void place(const Canvas &piece, int x, int y);
    static float stronger(float cover);
};

Mask mixed(Mask a, float much, const Mask &b, float more);      // both added up; they have the same place
Mask soft(const Mask &m, float radius);         // spread out; what would leave the mask is lost, so it needs room of three times the radius

typedef std::vector<Font::Point> Line;          // y goes down here
Line curve(const Line &corners);                // through every third point, drawn towards those between
Line spiral(float x, float y, float radius, float from, float turns);
void stroke(Mask &m, const Line &l, float begin, float middle, float end);      // how thick it is
void leaf(Mask &m, float x, float y, float length, float angle);
float cloudy(float x, float y, int seed);       // 0 to 1, uneven like metal
